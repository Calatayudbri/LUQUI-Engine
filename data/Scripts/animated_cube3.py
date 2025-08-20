# sphere3_orbit.py - Esfera 3 orbitando alrededor del UFO
import math
import luqui_ecs as ecs

# Variables globales
time_elapsed = 0.0
orbit_radius = 8.0      # Radio de la órbita
orbit_speed = 0.5       # Velocidad de órbita

# Posición del UFO (centro de órbita)
center_x = 25.0
center_y = 20.0
center_z = -34.0

# Offset inicial para que empiece en una posición diferente (180 grados)
initial_angle_offset = math.pi  # 180 grados en radianes

def start(entity_id):
    """Función llamada cuando se inicializa el script"""
    print(f"Sphere 3 orbit script started for entity {entity_id}")
    print(f"Starting at 180° offset from Sphere 1")
    
    global time_elapsed
    time_elapsed = 0.0
    
    # Establecer escala inicial
    ecs.set_scale(entity_id, 0.001, 0.001, 0.001)
    
    # Posición inicial en la órbita (180 grados)
    initial_x = center_x + orbit_radius * math.cos(initial_angle_offset)
    initial_z = center_z + orbit_radius * math.sin(initial_angle_offset)
    ecs.set_position(entity_id, initial_x, center_y, initial_z)

def update(entity_id, delta_time):
    """Función llamada cada frame para actualizar la órbita"""
    global time_elapsed
    time_elapsed += delta_time
    
    # Calcular ángulo de órbita con offset inicial
    angle = (time_elapsed * orbit_speed * 2.0 * math.pi) + initial_angle_offset
    
    # Calcular nueva posición orbital en el plano XZ
    new_x = center_x + orbit_radius * math.cos(angle)
    new_z = center_z + orbit_radius * math.sin(angle)
    new_y = center_y + 2.0 * math.sin(time_elapsed * 1.5 + initial_angle_offset)  # Movimiento vertical desfasado
    
    # Establecer nueva posición
    ecs.set_position(entity_id, new_x, new_y, new_z)
    
    # Rotar la esfera mientras orbita
    ecs.add_rotation(entity_id, 0.0, 180.0 * delta_time, 0.0)