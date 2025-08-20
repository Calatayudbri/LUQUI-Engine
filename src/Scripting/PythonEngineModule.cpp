#include <Python.h>
#include <string>
#include <algorithm>
#include <glm/glm.hpp>
#include "Scripting/PythonEngineModule.hpp"
#include "ECS/ECSManager.hpp"
#include "ECS/Component.hpp"

// Global reference to the ECS manager for Python module functions
static ECSManager* g_ECSManager = nullptr;

// Function to set the ECS manager reference for Python functions
void setEngineECSManager(ECSManager* ecsManager)
{
  g_ECSManager = ecsManager;
}

// Python module method implementations

// Get a component property for an entity
static PyObject* engine_get_component_property(PyObject* self, PyObject* args)
{
  unsigned int entityId;
  const char* componentType;
  const char* propertyName;

  if (!PyArg_ParseTuple(args, "Iss", &entityId, &componentType, &propertyName)) {
    PyErr_SetString(PyExc_TypeError, "Invalid arguments: Expected entity ID, component type, and property name");
    return nullptr;
  }

  if (!g_ECSManager) {
    PyErr_SetString(PyExc_RuntimeError, "ECS Manager not initialized");
    return nullptr;
  }

  // Convert entityId to Entity type
  Entity entity = static_cast<Entity>(entityId);

  // Make case-insensitive check for component type
  std::string compType = componentType;
  std::transform(compType.begin(), compType.end(), compType.begin(), ::tolower);

  // Handle different component types
  if (compType == "transform") {
    auto transformOpt = g_ECSManager->getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      PyErr_SetString(PyExc_ValueError, "Entity doesn't have a TransformComponent");
      return nullptr;
    }

    auto& transform = *transformOpt.value();
    std::string propName = propertyName;

    // Return the appropriate property value
    if (propName == "position_x") return PyFloat_FromDouble(transform.position.x);
    if (propName == "position_y") return PyFloat_FromDouble(transform.position.y);
    if (propName == "position_z") return PyFloat_FromDouble(transform.position.z);
    if (propName == "rotation_x") return PyFloat_FromDouble(transform.rotation.x);
    if (propName == "rotation_y") return PyFloat_FromDouble(transform.rotation.y);
    if (propName == "rotation_z") return PyFloat_FromDouble(transform.rotation.z);
    if (propName == "scale_x") return PyFloat_FromDouble(transform.scale.x);
    if (propName == "scale_y") return PyFloat_FromDouble(transform.scale.y);
    if (propName == "scale_z") return PyFloat_FromDouble(transform.scale.z);

    PyErr_SetString(PyExc_ValueError, "Invalid property name for TransformComponent");
    return nullptr;
  }
  else if (compType == "light") {
    auto lightOpt = g_ECSManager->getComponent<LightComponent>(entity);
    if (!lightOpt.has_value()) {
      PyErr_SetString(PyExc_ValueError, "Entity doesn't have a LightComponent");
      return nullptr;
    }

    auto& light = *lightOpt.value();
    std::string propName = propertyName;

    // Return the appropriate property value
    if (propName == "type") return PyLong_FromLong(static_cast<int>(light.type));
    if (propName == "color_r") return PyFloat_FromDouble(light.color.r);
    if (propName == "color_g") return PyFloat_FromDouble(light.color.g);
    if (propName == "color_b") return PyFloat_FromDouble(light.color.b);
    if (propName == "intensity") return PyFloat_FromDouble(light.intensity);
    if (propName == "radius") return PyFloat_FromDouble(light.radius);

    PyErr_SetString(PyExc_ValueError, "Invalid property name for LightComponent");
    return nullptr;
  }
  else if (compType == "camera") {
    auto cameraOpt = g_ECSManager->getComponent<CameraComponent>(entity);
    if (!cameraOpt.has_value()) {
      PyErr_SetString(PyExc_ValueError, "Entity doesn't have a CameraComponent");
      return nullptr;
    }

    auto& camera = *cameraOpt.value();
    std::string propName = propertyName;

    // Return the appropriate property value
    if (propName == "position_x") return PyFloat_FromDouble(camera.position.x);
    if (propName == "position_y") return PyFloat_FromDouble(camera.position.y);
    if (propName == "position_z") return PyFloat_FromDouble(camera.position.z);
    if (propName == "fov") return PyFloat_FromDouble(camera.fov);
    if (propName == "near_plane") return PyFloat_FromDouble(camera.nearPlane);
    if (propName == "far_plane") return PyFloat_FromDouble(camera.farPlane);

    PyErr_SetString(PyExc_ValueError, "Invalid property name for CameraComponent");
    return nullptr;
  }

  PyErr_SetString(PyExc_ValueError, "Unsupported component type");
  return nullptr;
}

// Set a component property for an entity
static PyObject* engine_set_component_property(PyObject* self, PyObject* args)
{
  unsigned int entityId;
  const char* componentType;
  const char* propertyName;
  PyObject* value;

  if (!PyArg_ParseTuple(args, "IssO", &entityId, &componentType, &propertyName, &value)) {
    PyErr_SetString(PyExc_TypeError, "Invalid arguments");
    return nullptr;
  }

  if (!g_ECSManager) {
    PyErr_SetString(PyExc_RuntimeError, "ECS Manager not initialized");
    return nullptr;
  }

  // Convert entityId to Entity type
  Entity entity = static_cast<Entity>(entityId);

  // Make case-insensitive check for component type
  std::string compType = componentType;
  std::transform(compType.begin(), compType.end(), compType.begin(), ::tolower);

  // Handle different component types
  if (compType == "transform") {
    auto transformOpt = g_ECSManager->getComponent<TransformComponent>(entity);
    if (!transformOpt.has_value()) {
      PyErr_SetString(PyExc_ValueError, "Entity doesn't have a TransformComponent");
      return nullptr;
    }

    std::string propName = propertyName;
    float floatValue = 0.0f;

    // Convert the Python value to a float
    if (PyFloat_Check(value)) {
      floatValue = static_cast<float>(PyFloat_AsDouble(value));
    }
    else if (PyLong_Check(value)) {
      floatValue = static_cast<float>(PyLong_AsLong(value));
    }
    else {
      PyErr_SetString(PyExc_TypeError, "Value must be a number");
      return nullptr;
    }

    // Set the property using the editComponent method
    bool success = g_ECSManager->editComponent<TransformComponent>(entity,
      [propName, floatValue](TransformComponent& transform) {
        if (propName == "position_x") transform.position.x = floatValue;
        else if (propName == "position_y") transform.position.y = floatValue;
        else if (propName == "position_z") transform.position.z = floatValue;
        else if (propName == "rotation_x") transform.rotation.x = floatValue;
        else if (propName == "rotation_y") transform.rotation.y = floatValue;
        else if (propName == "rotation_z") transform.rotation.z = floatValue;
        else if (propName == "scale_x") transform.scale.x = floatValue;
        else if (propName == "scale_y") transform.scale.y = floatValue;
        else if (propName == "scale_z") transform.scale.z = floatValue;
      });

    if (success) {
      Py_RETURN_TRUE;
    }
    else {
      PyErr_SetString(PyExc_RuntimeError, "Failed to set property");
      return nullptr;
    }
  }
  else if (compType == "light") {
    auto lightOpt = g_ECSManager->getComponent<LightComponent>(entity);
    if (!lightOpt.has_value()) {
      PyErr_SetString(PyExc_ValueError, "Entity doesn't have a LightComponent");
      return nullptr;
    }

    std::string propName = propertyName;
    float floatValue = 0.0f;
    int intValue = 0;

    // Check value type and convert
    if (propName == "type") {
      if (!PyLong_Check(value)) {
        PyErr_SetString(PyExc_TypeError, "Value must be an integer for light type");
        return nullptr;
      }
      intValue = PyLong_AsLong(value);
    }
    else {
      if (PyFloat_Check(value)) {
        floatValue = static_cast<float>(PyFloat_AsDouble(value));
      }
      else if (PyLong_Check(value)) {
        floatValue = static_cast<float>(PyLong_AsLong(value));
      }
      else {
        PyErr_SetString(PyExc_TypeError, "Value must be a number");
        return nullptr;
      }
    }

    // Set the property
    bool success = g_ECSManager->editComponent<LightComponent>(entity,
      [propName, floatValue, intValue](LightComponent& light) {
        if (propName == "type") light.type = static_cast<LightType>(intValue);
        else if (propName == "color_r") light.color.r = floatValue;
        else if (propName == "color_g") light.color.g = floatValue;
        else if (propName == "color_b") light.color.b = floatValue;
        else if (propName == "intensity") light.intensity = floatValue;
        else if (propName == "radius") light.radius = floatValue;
      });

    if (success) {
      Py_RETURN_TRUE;
    }
    else {
      PyErr_SetString(PyExc_RuntimeError, "Failed to set property");
      return nullptr;
    }
  }
  else if (compType == "camera") {
    auto cameraOpt = g_ECSManager->getComponent<CameraComponent>(entity);
    if (!cameraOpt.has_value()) {
      PyErr_SetString(PyExc_ValueError, "Entity doesn't have a CameraComponent");
      return nullptr;
    }

    std::string propName = propertyName;
    float floatValue = 0.0f;

    // Convert the Python value to a float
    if (PyFloat_Check(value)) {
      floatValue = static_cast<float>(PyFloat_AsDouble(value));
    }
    else if (PyLong_Check(value)) {
      floatValue = static_cast<float>(PyLong_AsLong(value));
    }
    else {
      PyErr_SetString(PyExc_TypeError, "Value must be a number");
      return nullptr;
    }

    // Set the property
    bool success = g_ECSManager->editComponent<CameraComponent>(entity,
      [propName, floatValue](CameraComponent& camera) {
        if (propName == "position_x") camera.position.x = floatValue;
        else if (propName == "position_y") camera.position.y = floatValue;
        else if (propName == "position_z") camera.position.z = floatValue;
        else if (propName == "fov") camera.fov = floatValue;
        else if (propName == "near_plane") camera.nearPlane = floatValue;
        else if (propName == "far_plane") camera.farPlane = floatValue;

        // Update view/projection matrices after changing properties
        if (propName.find("position") != std::string::npos) {
          camera.updateViewMatrix();
        }
        else if (propName == "fov" || propName == "near_plane" || propName == "far_plane") {
          camera.updateProjectionMatrix();
        }
      });

    if (success) {
      Py_RETURN_TRUE;
    }
    else {
      PyErr_SetString(PyExc_RuntimeError, "Failed to set property");
      return nullptr;
    }
  }

  PyErr_SetString(PyExc_ValueError, "Unsupported component type");
  return nullptr;
}

// Create an entity
static PyObject* engine_create_entity(PyObject* self, PyObject* args)
{
  if (!g_ECSManager) {
    PyErr_SetString(PyExc_RuntimeError, "ECS Manager not initialized");
    return nullptr;
  }

  Entity entity = g_ECSManager->createEntity();
  return PyLong_FromUnsignedLong(entity);
}

// Destroy an entity
static PyObject* engine_destroy_entity(PyObject* self, PyObject* args)
{
  unsigned int entityId;

  if (!PyArg_ParseTuple(args, "I", &entityId)) {
    PyErr_SetString(PyExc_TypeError, "Invalid argument: Expected entity ID");
    return nullptr;
  }

  if (!g_ECSManager) {
    PyErr_SetString(PyExc_RuntimeError, "ECS Manager not initialized");
    return nullptr;
  }

  Entity entity = static_cast<Entity>(entityId);
  g_ECSManager->destroyEntity(entity);

  Py_RETURN_NONE;
}

// Check if an entity is alive
static PyObject* engine_is_entity_alive(PyObject* self, PyObject* args)
{
  unsigned int entityId;

  if (!PyArg_ParseTuple(args, "I", &entityId)) {
    PyErr_SetString(PyExc_TypeError, "Invalid argument: Expected entity ID");
    return nullptr;
  }

  if (!g_ECSManager) {
    PyErr_SetString(PyExc_RuntimeError, "ECS Manager not initialized");
    return nullptr;
  }

  Entity entity = static_cast<Entity>(entityId);
  bool isAlive = g_ECSManager->isEntityAlive(entity);

  if (isAlive) {
    Py_RETURN_TRUE;
  }
  else {
    Py_RETURN_FALSE;
  }
}

// Add a component to an entity
static PyObject* engine_add_component(PyObject* self, PyObject* args)
{
  unsigned int entityId;
  const char* componentType;

  if (!PyArg_ParseTuple(args, "Is", &entityId, &componentType)) {
    PyErr_SetString(PyExc_TypeError, "Invalid arguments: Expected entity ID and component type");
    return nullptr;
  }

  if (!g_ECSManager) {
    PyErr_SetString(PyExc_RuntimeError, "ECS Manager not initialized");
    return nullptr;
  }

  Entity entity = static_cast<Entity>(entityId);
  std::string compType = componentType;
  std::transform(compType.begin(), compType.end(), compType.begin(), ::tolower);

  int result = -1;

  if (compType == "transform") {
    result = g_ECSManager->addComponent<TransformComponent>(entity);
    // Initialize with default values
    if (result == 0) {
      g_ECSManager->editComponent<TransformComponent>(entity, [](TransformComponent& transform) {
        transform.position = glm::vec3(0.0f, 0.0f, 0.0f);
        transform.rotation = glm::vec3(0.0f, 0.0f, 0.0f);
        transform.scale = glm::vec3(1.0f, 1.0f, 1.0f);
        });
    }
  }
  else if (compType == "light") {
    result = g_ECSManager->addComponent<LightComponent>(entity);
    // Initialize with default values
    if (result == 0) {
      g_ECSManager->editComponent<LightComponent>(entity, [](LightComponent& light) {
        light.type = LightType::Point;
        light.color = glm::vec3(1.0f, 1.0f, 1.0f);
        light.intensity = 1.0f;
        light.radius = 10.0f;
        });
    }
  }
  else if (compType == "camera") {
    result = g_ECSManager->addComponent<CameraComponent>(entity);
    // The CameraComponent constructor already sets defaults
  }
  else if (compType == "script") {
    result = g_ECSManager->addComponent<ScriptComponent>(entity);
  }

  if (result == 0) {
    Py_RETURN_TRUE;
  }
  else {
    PyErr_SetString(PyExc_RuntimeError, "Failed to add component");
    return nullptr;
  }
}

// Check if an entity has a specific component
static PyObject* engine_has_component(PyObject* self, PyObject* args)
{
  unsigned int entityId;
  const char* componentType;

  if (!PyArg_ParseTuple(args, "Is", &entityId, &componentType)) {
    PyErr_SetString(PyExc_TypeError, "Invalid arguments: Expected entity ID and component type");
    return nullptr;
  }

  if (!g_ECSManager) {
    PyErr_SetString(PyExc_RuntimeError, "ECS Manager not initialized");
    return nullptr;
  }

  Entity entity = static_cast<Entity>(entityId);
  std::string compType = componentType;
  std::transform(compType.begin(), compType.end(), compType.begin(), ::tolower);

  bool hasComponent = false;

  if (compType == "transform") {
    hasComponent = g_ECSManager->getComponent<TransformComponent>(entity).has_value();
  }
  else if (compType == "light") {
    hasComponent = g_ECSManager->getComponent<LightComponent>(entity).has_value();
  }
  else if (compType == "camera") {
    hasComponent = g_ECSManager->getComponent<CameraComponent>(entity).has_value();
  }
  else if (compType == "script") {
    hasComponent = g_ECSManager->getComponent<ScriptComponent>(entity).has_value();
  }

  if (hasComponent) {
    Py_RETURN_TRUE;
  }
  else {
    Py_RETURN_FALSE;
  }
}

// Method definitions for the Python module
static PyMethodDef EngineMethods[] = {
    {"get_component_property", engine_get_component_property, METH_VARARGS, "Get a component property for an entity"},
    {"set_component_property", engine_set_component_property, METH_VARARGS, "Set a component property for an entity"},
    {"create_entity", engine_create_entity, METH_NOARGS, "Create a new entity"},
    {"destroy_entity", engine_destroy_entity, METH_VARARGS, "Destroy an entity"},
    {"is_entity_alive", engine_is_entity_alive, METH_VARARGS, "Check if an entity is alive"},
    {"add_component", engine_add_component, METH_VARARGS, "Add a component to an entity"},
    {"has_component", engine_has_component, METH_VARARGS, "Check if an entity has a specific component"},
    {nullptr, nullptr, 0, nullptr}
};

// Module definition
static PyModuleDef EngineModule = {
    PyModuleDef_HEAD_INIT,
    "engine",
    "Python interface for the LUQUI Engine",
    -1,
    EngineMethods,
    nullptr,
    nullptr,
    nullptr,
    nullptr
};

// Module initialization function
PyMODINIT_FUNC PyInit_engine(void)
{
  std::cout << "Inicializando módulo engine para Python..." << std::endl;

  static PyMethodDef EngineMethods[] = {
    // Definición de métodos vacía por ahora
    {nullptr, nullptr, 0, nullptr}  // Sentinel
  };

  //static PyModuleDef EngineModule = {
  //    PyModuleDef_HEAD_INIT,
  //    "engine",                      // Nombre del módulo
  //    "Python interface for LUQUI Engine",  // Descripción
  //    -1,                            // Tamaño por thread (-1 = global)
  //    EngineMethods,                 // Métodos
  //    nullptr, nullptr, nullptr, nullptr
  //};

  PyObject* pModule = PyModule_Create(&EngineModule);
  if (!pModule) {
    std::cerr << "Error al crear el módulo engine" << std::endl;
    return nullptr;
  }

  std::cout << "Módulo engine creado correctamente" << std::endl;
  return pModule;
}

// Function to load the engine module from a shared library
void initializeEngineModule()
{
  try {
    std::cout << "Inicializando sistema de scripting Python..." << std::endl;

    // Primero registramos el módulo engine ANTES de inicializar Python
    std::cout << "Registro del módulo 'engine'..." << std::endl;

    if (PyImport_AppendInittab("engine", PyInit_engine) == -1) {
      std::cerr << "No se pudo registrar el módulo 'engine'" << std::endl;
      return;
    }

    // Después inicializamos Python
    std::cout << "Inicializando Python..." << std::endl;
    try {
      Py_Initialize();
    }
    catch (const std::exception& e) {
      std::cerr << "Error al inicializar Python: " << e.what() << std::endl;
      return;
    }
    std::cout << "Python inicializado correctamente" << std::endl;

    // Ahora verificamos que Python funciona
    std::cout << "Ejecutando comando Python básico..." << std::endl;
    // Usa comillas simples en lugar de caracteres especiales que podrían causar problemas de codificación
    PyRun_SimpleString("print('Python funciona!')\n"
      "import sys\n"
      "print('Rutas de Python:', sys.path)");

    // Para verificar que se puede importar el módulo
    PyRun_SimpleString(
      "try:\n"
      "    import engine\n"
      "    print('Modulo engine importado correctamente')\n"
      "except ImportError as e:\n"
      "    print('Error al importar engine:', e)\n"
    );

    std::cout << "Módulo engine inicializado correctamente" << std::endl;
  }
  catch (const std::exception& e) {
    std::cerr << "Error al inicializar el módulo de Python: " << e.what() << std::endl;
  }
  catch (...) {
    std::cerr << "Error desconocido al inicializar el módulo de Python" << std::endl;
  }
}