#include "Scripting/PythonScript.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>

// Initialize static members
bool PythonScript::pythonInitialized = false;

PythonScript::PythonScript(const std::string& filepath)
  : filepath(filepath), pyModule(nullptr), isValid(false)
{
  // Make sure Python is initialized
  if (!pythonInitialized) {
    initPythonInterpreter();
  }

  // Extract filename from path for easier reference
  filename = std::filesystem::path(filepath).filename().string();

  // Load the script content
  content = readFileContent(filepath);

  // Get the last modified time for hot-reloading checks
  lastModifiedTime = getLastModifiedTime();

  // Load and compile the script
  loadScript();
}

PythonScript::~PythonScript()
{
  // Usar py::gil_scoped_acquire para asegurar que tenemos el GIL cuando liberamos el módulo
  try {
    if (pyModule) {
      py::gil_scoped_acquire acquire;
      pyModule.reset();
    }
  }
  catch (const std::exception& e) {
    std::cerr << "Exception in PythonScript destructor: " << e.what() << std::endl;
  }
}

void PythonScript::initPythonInterpreter()
{
  if (pythonInitialized) {
    std::cout << "Python interpreter already initialized" << std::endl;
    return;
  }

  std::cout << "Initializing Python interpreter with pybind11..." << std::endl;

  try {
    // Configurar opciones de inicialización (opcional)
    py::initialize_interpreter(false); // false = no inicializar señales

    if (!Py_IsInitialized()) {
      throw std::runtime_error("Failed to initialize Python interpreter");
    }

    // Adquirir el GIL para configuraciones iniciales
    {
      py::gil_scoped_acquire acquire;

      // Configure Python's import system
      py::module_ sys = py::module_::import("sys");
      sys.attr("path").attr("append")(".");
      sys.attr("path").attr("append")("../data/Scripts");

      // Output diagnostic information
      py::print("Python paths:", sys.attr("path"));
      py::print("Python version:", sys.attr("version"));
    }

    pythonInitialized = true;
    std::cout << "Python interpreter initialized successfully with pybind11" << std::endl;
  }
  catch (const std::exception& e) {
    std::cerr << "Error initializing Python interpreter: " << e.what() << std::endl;
    throw;
  }
}

void PythonScript::finalizePythonInterpreter() {
  if (!pythonInitialized) {
    return;
  }

  std::cout << "Finalizando intérprete de Python..." << std::endl;

  try {
    // 1. Verificar que no haya hilos Python ejecutándose
    if (PyGILState_GetThisThreadState() != nullptr) {
      py::gil_scoped_acquire acquire;

      // 2. Limpiar módulos y referencias creados
      py::module::import("sys").attr("modules")["luqui_ecs"] = py::none();

      // 3. Ejecutar recolección de basura
      py::module::import("gc").attr("collect")();
    }

    // 4. Establecer una bandera global para evitar futuros usos
    pythonInitialized = false;

    // 5. Finalizar intérprete solo si somos los últimos en usarlo
    if (Py_IsInitialized()) {
      py::finalize_interpreter();
      std::cout << "Intérprete de Python finalizado correctamente" << std::endl;
    }
  }
  catch (const std::exception& e) {
    std::cerr << "Error durante finalización de Python: " << e.what() << std::endl;
  }
}

bool PythonScript::loadScript()
{
  // Clean up previous module
  if (pyModule) {
    py::gil_scoped_acquire acquire;
    pyModule.reset();
  }

  isValid = false;

  try {
    // Check file existence
    if (!std::filesystem::exists(filepath)) {
      std::cerr << "Script file does not exist: " << filepath << std::endl;
      return false;
    }

    std::cout << "Loading script: " << filename << std::endl;

    // Usar un bloque gil_scoped_acquire para todas las operaciones de Python
    py::gil_scoped_acquire acquire;

    // Create a unique module name to avoid conflicts
    std::string moduleName = filename;
    size_t extPos = moduleName.rfind(".py");
    if (extPos != std::string::npos) {
      moduleName = moduleName.substr(0, extPos);
    }

    // Use a more direct approach to load the script
    py::dict globals = py::dict();
    globals["__file__"] = filepath;

    // Execute the script in its own namespace
    py::eval_file(filepath, globals);

    // Store the namespace in our module variable
    // We'll create a simple wrapper that holds the globals dictionary
    std::string uniqueModuleName = moduleName + "_" + std::to_string(reinterpret_cast<uintptr_t>(this));

    // Create a module object to wrap our globals
    py::module_ types = py::module_::import("types");
    pyModule = std::make_unique<py::module_>(types.attr("ModuleType")(uniqueModuleName));

    // Copy the globals to the module's __dict__
    for (auto item : globals) {
      std::string key = py::str(item.first);
      if (key != "__builtins__") { // Skip builtins
        pyModule->attr("__dict__")[item.first] = item.second;
      }
    }

    isValid = true;
    std::cout << "Successfully loaded Python script: " << filename << std::endl;
    return true;
  }
  catch (const py::error_already_set& e) {
    std::cerr << "Python error loading script " << filename << ": " << e.what() << std::endl;
    return false;
  }
  catch (const std::exception& e) {
    std::cerr << "Error loading Python script: " << e.what() << std::endl;
    return false;
  }
}
void PythonScript::start(unsigned int entityId)
{
  if (!isValid || !pyModule) {
    std::cerr << "Cannot call start() - script is not valid: " << filename << std::endl;
    return;
  }

  std::cout << "Calling start() method for entity " << entityId << " in script " << filename << std::endl;

  try {
    // Adquirir GIL para operaciones de Python
    py::gil_scoped_acquire acquire;

    // Check if the start function exists
    if (py::hasattr(*pyModule, "start")) {
      (*pyModule).attr("start")(entityId);
    }
  }
  catch (const py::error_already_set& e) {
    std::cerr << "Python error in start(): " << e.what() << std::endl;
  }
}
void PythonScript::update(unsigned int entityId, float deltaTime)
{
  if (!isValid || !pyModule) return;

  try {
    // Adquirir GIL para operaciones de Python
    py::gil_scoped_acquire acquire;

    // Check if the update function exists
    if (py::hasattr(*pyModule, "update")) {
      (*pyModule).attr("update")(entityId, deltaTime);
    }
  }
  catch (const py::error_already_set& e) {
    std::cerr << "Python error in update(): " << e.what() << std::endl;
  }
}

bool PythonScript::checkAndReload()
{
  auto currentModTime = getLastModifiedTime();

  // If file modification time has changed, reload the script
  if (currentModTime != lastModifiedTime) {
    std::cout << "Detected change in script: " << filename << ". Reloading..." << std::endl;

    // Update the content and timestamp
    content = readFileContent(filepath);
    lastModifiedTime = currentModTime;

    // Reload the script
    return loadScript();
  }

  return false;  // No reload needed
}

std::string PythonScript::getContent() const
{
  return content;
}

std::string PythonScript::getFilename() const
{
  return filename;
}

std::string PythonScript::readFileContent(const std::filesystem::path& filepath)
{
  std::cout << "Reading script file: " << filepath.string() << std::endl;

  std::ifstream file(filepath);
  if (!file.is_open()) {
    throw std::runtime_error("Failed to open script file: " + filepath.string());
  }

  std::stringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

std::filesystem::file_time_type PythonScript::getLastModifiedTime() const
{
  try {
    return std::filesystem::last_write_time(filepath);
  }
  catch (const std::filesystem::filesystem_error& e) {
    std::cerr << "Error getting file modification time: " << e.what() << std::endl;
    return std::filesystem::file_time_type();
  }
}

void PythonScript::reportPythonError() const
{
  try {
    // Let pybind11 handle the error formatting
    throw;
  }
  catch (const py::error_already_set& e) {
    std::cerr << "Python error in script " << filename << ": " << e.what() << std::endl;
  }
  catch (const std::exception& e) {
    std::cerr << "Error in script " << filename << ": " << e.what() << std::endl;
  }
}