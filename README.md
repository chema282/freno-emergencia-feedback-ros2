# Freno de Emergencia y Feedback Háptico para TurtleBot3 (ROS 2) 

Este paquete contiene un nodo de seguridad desarrollado en **C++ para ROS 2 (Jazzy)**. El sistema controla un TurtleBot3 en Gazebo y actúa como un supervisor de seguridad: procesa los datos del entorno y, si detecta un obstáculo inminente, detiene el robot de forma autónoma. 

Simultáneamente, el sistema interactúa con el hardware físico enviando una señal de retroalimentación háptica (Force Feedback) a un mando de PS4 para avisar al usuario de la colisión.

## Características Técnicas
* **Procesamiento LiDAR:** Filtrado asíncrono del tópico `/scan` (`sensor_msgs/msg/LaserScan`). Extrae únicamente el cono de visión frontal para calcular la distancia de impacto, descartando obstáculos laterales.
* **Freno Autónomo (Override):** Intervención sobre los comandos de teleoperación en el tópico `/cmd_vel` cuando la distancia frontal es menor a 0.5m.
* **Control de Hardware (Histéresis):** Máquina de estados implementada para el control de vibración del mando, evitando la saturación del bus USB mediante histéresis cuando el robot oscila en el umbral de seguridad.

## Requisitos del Sistema
* Ubuntu / Linux
* ROS 2 Jazzy
* Gazebo (Simulador)
* Paquetes de TurtleBot3 para ROS 2
* Paquete `joy` de ROS 2 (`ros-jazzy-joy`)
* Un mando físico de PS4

## Instalación y Compilación

Clona este repositorio en el directorio `src` de tu workspace y compílalo:
```bash
cd ~/ros2_ws/src
git clone [https://github.com/chema282/freno-emergencia-feedback-ros2.git](https://github.com/chema282/freno-emergencia-feedback-ros2.git)
cd ~/ros2_ws
colcon build --packages-select seguridad_ps4
source install/setup.bash
```
## Ejecución paso a paso

Para probar la simulación completa, abre varias terminales y ejecuta lo siguiente:

1. Lanzar el entorno simulado con el TurtleBot3:
```
export TURTLEBOT3_MODEL=burger
ros2 launch turtlebot3_gazebo turtlebot3_world.launch.py
```
2. Habilitar permisos y lanzar el nodo Joy:
```
sudo chmod a+rw /dev/input/event*
ros2 run joy joy_node
```
3. Lanzar el conversor para poder usar el mando correctamente y controlarlo con el joystick izquierdo:
```
ros2 run teleop_twist_joy teleop_node --ros-args -r cmd_vel:=/mando_vel -p axis_linear.x:=1 -p axis_angular.yaw:=0 -p enable_button:=5
```
4. Ejecutar el nodo de seguridad:
```
ros2 run seguridad_ps4 nombre_de_tu_ejecutable
```
*(Asegúrate de cambiar "nombre_de_tu_ejecutable" por el nombre real de tu nodo definido en el CMakeLists.txt)*
