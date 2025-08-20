#ifndef __PYTHON_SCRIPT__
#define __PYTHON_SCRIPT__

#include <string>
#include <filesystem>
#include <memory>
#include <optional>
#include <any>
#include <pybind11/pybind11.h>
#include <pybind11/embed.h>

namespace py = pybind11;

/**
 * @class PythonScript
 * @brief Wrapper class for Python scripting using pybind11.
 *
 * The PythonScript class provides a high-level interface for loading and executing
 * Python scripts using the pybind11 library. It manages scripts and provides methods
 * for calling Python functions and handling script reloading.
 */
class PythonScript {
public:
  /**
   * @brief Constructor that loads a Python script file.
   *
   * @param filepath Path to the Python script file to load.
   */
  PythonScript(const std::string& filepath);

  /**
   * @brief Default destructor.
   */
  ~PythonScript();

  /**
   * @brief Deleted copy constructor to prevent multiple references to same Python objects.
   */
  PythonScript(const PythonScript&) = delete;

  /**
   * @brief Deleted assignment operator to prevent multiple references to same Python objects.
   */
  PythonScript& operator=(const PythonScript&) = delete;

  /**
   * @brief Executes the script's start method if available.
   *
   * @param entityId The ID of the entity this script is attached to.
   */
  void start(unsigned int entityId);

  /**
   * @brief Executes the script's update method if available.
   *
   * @param entityId The ID of the entity this script is attached to.
   * @param deltaTime Time elapsed since the last update in seconds.
   */
  void update(unsigned int entityId, float deltaTime);

  /**
   * @brief Checks if the script file has been modified and reloads it if necessary.
   *
   * @return True if the script was reloaded, false otherwise.
   */
  bool checkAndReload();

  /**
   * @brief Gets the content of the loaded script.
   *
   * @return The script content as a string.
   */
  std::string getContent() const;

  /**
   * @brief Gets the filename of the script.
   *
   * @return The filename as a string.
   */
  std::string getFilename() const;

  /**
   * @brief Sets a property in the script's module namespace.
   *
   * @tparam T The type of the value to set.
   * @param name The name of the property.
   * @param value The value to set.
   * @return True if successful, false otherwise.
   */
  template<typename T>
  bool setProperty(const std::string& name, const T& value);

  /**
   * @brief Gets a property from the script's module namespace.
   *
   * @tparam T The expected type of the returned value.
   * @param name The name of the property.
   * @return The value, or std::nullopt if not found or type mismatch.
   */
  template<typename T>
  std::optional<T> getProperty(const std::string& name) const;

  /**
   * @brief Initializes the Python interpreter if not already initialized.
   *
   * This is a static method that should be called once at the start of the application
   * before any scripts are loaded.
   */
  static void initPythonInterpreter();

  /**
   * @brief Finalizes the Python interpreter if needed.
   *
   * This is a static method that should be called once at the end of the application
   * to properly clean up Python resources.
   */
  static void finalizePythonInterpreter();

private:
  /**
   * @brief Loads the script file and imports it as a Python module.
   *
   * @return True if successful, false otherwise.
   */
  bool loadScript();

  /**
   * @brief Helper method to read the content of a file.
   *
   * @param filepath Path to the file to read.
   * @return The content of the file as a string.
   */
  std::string readFileContent(const std::filesystem::path& filepath);

  /**
   * @brief Gets the last modification time of the script file.
   *
   * @return The modification time point.
   */
  std::filesystem::file_time_type getLastModifiedTime() const;

  /**
   * @brief Reports a Python error if one has occurred.
   */
  void reportPythonError() const;

  // Path to the script file
  std::string filepath;

  // Content of the script file
  std::string content;

  // Just the filename part
  std::string filename;

  // Last modified time of the script file
  std::filesystem::file_time_type lastModifiedTime;

  // Python module object
  std::unique_ptr<py::module_> pyModule;

  // Flag indicating if the script module is valid
  bool isValid;

  // Flag to track if the Python interpreter is initialized
  static bool pythonInitialized;
};

// Template method implementations
template<typename T>
bool PythonScript::setProperty(const std::string& name, const T& value) {
  if (!isValid || !pyModule) return false;

  try {
    (*pyModule).attr(name.c_str()) = value;
    return true;
  }
  catch (const py::error_already_set& e) {
    std::cerr << "Python error in setProperty: " << e.what() << std::endl;
    return false;
  }
}

template<typename T>
std::optional<T> PythonScript::getProperty(const std::string& name) const {
  if (!isValid || !pyModule) return std::nullopt;

  try {
    if (!py::hasattr(*pyModule, name.c_str())) {
      return std::nullopt;
    }

    return (*pyModule).attr(name.c_str()).cast<T>();
  }
  catch (const py::error_already_set& e) {
    std::cerr << "Python error in getProperty: " << e.what() << std::endl;
    return std::nullopt;
  }
  catch (const py::cast_error& e) {
    std::cerr << "Type error in getProperty: " << e.what() << std::endl;
    return std::nullopt;
  }
}

#endif // __PYTHON_SCRIPT__