# animated_cube.py
# Script para hacer orbitar un cubo alrededor del "Obstacle 2"
# Basado en el script rotate_object.py que funciona

import math
import luqui_ecs as ecs

# Variables globales
time_elapsed = 0.0
orbit_radius = 15.0      # Radio de la órbita
orbit_speed = 0.5       # Velocidad de órbita (revoluciones por segundo)

# Posición del "Obstacle 2" (centro de órbita)
# Según el main.cpp: position = { -3.0f, 0.0f, 2.0f }
center_x = 25.0
center_y = 20.0
center_z = -34.0

def start(entity_id):
    """Función llamada cuando se inicializa el script"""
    print(f"Orbit script started for entity {entity_id}")
    print(f"Orbiting around Obstacle 2 at position: ({center_x}, {center_y}, {center_z})")
    print(f"Orbit radius: {orbit_radius}")
    print(f"Orbit speed: {orbit_speed} revolutions per second")
    
    global time_elapsed
    time_elapsed = 0.0
    
    # Establecer escala inicial (como en el script de ejemplo)
    ecs.set_scale(entity_id, 0.001, 0.001, 0.001)
    
    # Posición inicial en la órbita (empezar en el lado derecho del centro)
    initial_x = center_x + orbit_radius
    initial_z = center_z
    ecs.set_position(entity_id, initial_x, center_y + 1.0, initial_z)  # +1.0 en Y para que esté un poco elevado

def update(entity_id, delta_time):
    """Función llamada cada frame para actualizar la órbita"""
    global time_elapsed
    time_elapsed += delta_time
    
    # Calcular ángulo de órbita
    angle = time_elapsed * orbit_speed * 2.0 * math.pi
    
    # Calcular nueva posición orbital en el plano XZ
    new_x = center_x + orbit_radius * math.cos(angle)
    new_z = center_z + orbit_radius * math.sin(angle)
    new_y = center_y + 1.0 + 0.5 * math.sin(time_elapsed * 2.0)  # Un poco de movimiento vertical
    
    # Establecer nueva posición
    ecs.set_position(entity_id, new_x, new_y, new_z)
    
    # Rotar el cubo mientras orbita (como en el ejemplo)
    ecs.add_rotation(entity_id, 0.0, 180.0 * delta_time, 0.0)
    
    # Cada 5 segundos, mostrar información de debug
    if int(time_elapsed) % 5 == 0 and time_elapsed - int(time_elapsed) < delta_time:
        current_pos = ecs.get_position(entity_id)
        print(f"Orbit time: {time_elapsed:.1f}s - Position: ({current_pos[0]:.2f}, {current_pos[1]:.2f}, {current_pos[2]:.2f})")