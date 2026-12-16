# Supervisor de Seguridad y Feedback Háptico — TurtleBot3 (ROS 2)

[![ROS 2 Jazzy](https://img.shields.io/badge/ROS%202-Jazzy-22314E.svg)](#requisitos)
[![C++](https://img.shields.io/badge/Language-C%2B%2B-00599C.svg)](#estructura-del-paquete)
[![Gazebo](https://img.shields.io/badge/Sim-Gazebo%20%2B%20TurtleBot3-1B4D6E.svg)](#ejecución-paso-a-paso)
[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

Paquete en **C++ para ROS 2 Jazzy** (`seguridad_ps4`) que actúa como supervisor de seguridad sobre un **TurtleBot3** teleoperado en **Gazebo** mediante mando físico de PS4. El nodo monitoriza las lecturas del LiDAR (`/scan`), intercepta los comandos de velocidad del operador cuando detecta un obstáculo frontal inminente y devuelve retroalimentación háptica por USB (`Force Feedback`) al mando para alertar de la parada.

![Demostración del supervisor de seguridad háptico sobre TurtleBot3 en Gazebo](docs/turtlebot3-supervisor.gif)

## Arquitectura y flujo de tópicos

```text
  Mando PS4 (USB) ──► joy_node ──► teleop_twist_joy ──► /mando_vel (Twist)
                         ▲                                      │
                         │                                      ▼
               /joy/set_feedback                    ┌───────────────────────┐
                 (JoyFeedback) ◄────────────────────┤   freno_ps4_node      │
                                                    │  (FrenoEmergenciaNode)│
        TurtleBot3 LiDAR ──► /scan (LaserScan) ────►│  Histéresis 0.55/0.60m│
                                                    └───────────┬───────────┘
                                                                │
                                                                ▼
                                                     /cmd_vel (TwistStamped)
                                                                │
                                                                ▼
                                                       TurtleBot3 (Gazebo)
```

| Tópico | Dirección | Tipo de mensaje | Descripción |
| :--- | :---: | :--- | :--- |
| `/scan` | Suscripción | `sensor_msgs/msg/LaserScan` | Lectura frontal del LiDAR para medir distancia al obstáculo |
| `/mando_vel` | Suscripción | `geometry_msgs/msg/Twist` | Consignas de teleoperación procedentes de `teleop_twist_joy` |
| `/cmd_vel` | Publicación | `geometry_msgs/msg/TwistStamped` | Consigna final supervisada enviada al TurtleBot3 (frenada a `0` ante peligro) |
| `/joy/set_feedback` | Publicación | `sensor_msgs/msg/JoyFeedback` | Control de vibración USB (`TYPE_RUMBLE`) sobre el mando de PS4 |

## Características técnicas

* **Intercepción segura sobre `/cmd_vel`:** filtra los comandos de avance (`linear.x > 0`) cuando la distancia frontal medida desciende por debajo de `0,55 m`, publicando velocidad cero de forma autónoma mientras permite dar marcha atrás (`linear.x <= 0`) para despejar el obstáculo.
* **Máquina de estados con histéresis (`0,55 m / 0,60 m`):** activa la vibración al cruzar `≤ 0,55 m` y solo la desactiva al superar `> 0,60 m` o retroceder, enviando únicamente transiciones de estado (`intensity = 1.0` / `0.0`) para evitar saturar el bus USB cuando el robot oscila cerca del umbral.
* **Integración nativa con ROS 2:** publicación de `geometry_msgs/msg/TwistStamped` con marca temporal (`this->now()`), compatible con el stack moderno de TurtleBot3 en ROS 2 Jazzy.

## Requisitos

* Ubuntu 24.04 / Linux con **ROS 2 Jazzy**
* **Gazebo** y paquetes de simulación de **TurtleBot3** (`turtlebot3_gazebo`)
* Paquetes de teleoperación con mando: `ros-jazzy-joy` y `ros-jazzy-teleop-twist-joy`
* Mando físico de PS4 conectado por USB

## Instalación y compilación

Clona el repositorio dentro del directorio `src` de tu workspace de ROS 2 y compila el paquete `seguridad_ps4`:

```bash
cd ~/ros2_ws/src
git clone https://github.com/chema282/freno-emergencia-feedback-ros2.git
cd ~/ros2_ws
colcon build --packages-select seguridad_ps4
source install/setup.bash
```

## Ejecución paso a paso

Abre cuatro terminales (con ROS 2 y el workspace cargados) y lanza cada componente en orden:

1. **Simulación de TurtleBot3 en Gazebo:**
   ```bash
   export TURTLEBOT3_MODEL=burger
   ros2 launch turtlebot3_gazebo turtlebot3_world.launch.py
   ```

2. **Permisos de dispositivo y nodo `joy` (mando PS4):**
   ```bash
   sudo chmod a+rw /dev/input/event*
   ros2 run joy joy_node
   ```

3. **Conversor joystick → `/mando_vel` (joystick izquierdo + botón de habilitación):**
   ```bash
   ros2 run teleop_twist_joy teleop_node --ros-args \
     -r cmd_vel:=/mando_vel \
     -p axis_linear.x:=1 \
     -p axis_angular.yaw:=0 \
     -p enable_button:=5
   ```

4. **Supervisor de seguridad y feedback háptico:**
   ```bash
   ros2 run seguridad_ps4 freno_ps4_node
   ```

## Estructura del paquete

```text
freno-emergencia-feedback-ros2/
├── CMakeLists.txt
├── package.xml
├── src/
│   └── freno_ps4.cpp       # Nodo C++ FrenoEmergenciaNode (freno + histéresis háptica)
├── docs/
│   └── turtlebot3-supervisor.gif
├── LICENSE
└── README.md
```

## Autor

**José María López Sánchez** — Ingeniería Electrónica, Robótica y Mecatrónica (UMA)  
Portfolio: [chema282.github.io](https://chema282.github.io) · GitHub: [@chema282](https://github.com/chema282)

## Licencia

Distribuido bajo licencia [MIT](LICENSE).
