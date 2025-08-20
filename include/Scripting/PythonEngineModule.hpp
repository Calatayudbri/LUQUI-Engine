#ifndef __ENGINE_MODULE__
#define __ENGINE_MODULE__ 1

// Forward declaration
class ECSManager;
#include <Python.h>
/**
 * @brief Sets the ECS manager to be used by the Python engine module.
 *
 * @param ecsManager Pointer to the ECS manager instance.
 */
void setEngineECSManager(ECSManager* ecsManager);

/**
 * @brief Initializes the engine Python module.
 *
 * This function registers the engine module with the Python interpreter
 * and makes it available for import in Python scripts.
 */
void initializeEngineModule();

/**
 * @brief Python module initialization function.
 *
 * This function is called by Python when importing the engine module.
 * It creates and initializes the module object.
 *
 * @return A pointer to the newly created module, or NULL if an error occurred.
 */
PyMODINIT_FUNC PyInit_engine(void);

#endif // __ENGINE_MODULE__