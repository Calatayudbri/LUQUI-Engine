# rotating_object.py
import math
import luqui_ecs as ecs

# Variables globales para el script
time_elapsed = 0.0
rotation_speed = 645.0  # grados por segundo
bounce_height = 240.0    # unidades
bounce_speed = 2.0     # velocidad de oscilación

def start(entity_id):
    """Función llamada cuando se inicializa el script"""
    print(f"Python script started for entity {entity_id}")
    global time_elapsed
    time_elapsed = 0.0
    
    # Establecer posición inicial
    ecs.set_position(entity_id, 0.0, 0.0, 0.0)
    
    # Establecer escala inicial
    ecs.set_scale(entity_id, 1.0, 1.0, 1.0)
    
    # Establecer rotación inicial
    ecs.set_rotation(entity_id, 0.0, 0.0, 0.0)

def update(entity_id, delta_time):
    """Función llamada cada frame para actualizar la entidad"""
    global time_elapsed
    time_elapsed += delta_time
    
    # 1. Rotación continua en el eje Y
    ecs.add_rotation(entity_id, 0.0, rotation_speed * delta_time, 0.0)
    
    # 2. Movimiento vertical oscilante (efecto de rebote)
    # current_position = ecs.get_position(entity_id)
    # bounce_value = math.sin(time_elapsed * bounce_speed) * bounce_height
    # ecs.set_position(entity_id, 
    #                  current_position[0],  # mantener X
    #                  bounce_value,         # nueva Y
    #                  current_position[2])  # mantener Z
    
    # 3. Efecto de pulso en la escala
    pulse_scale = 10.0 + math.sin(time_elapsed * 3.0)
    ecs.set_scale(entity_id, pulse_scale, pulse_scale, pulse_scale)
    
    # No es necesario devolver nada, ya hemos modificado la entidad directamente