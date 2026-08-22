#include "rclcpp/rclcpp.hpp" 
#include "sensor_msgs/msg/laser_scan.hpp" 
#include "geometry_msgs/msg/twist.hpp" 
#include "geometry_msgs/msg/twist_stamped.hpp" 
#include "sensor_msgs/msg/joy_feedback.hpp" 

class FrenoEmergenciaNode : public rclcpp::Node 
{
public: 
    FrenoEmergenciaNode() : Node("freno_emergencia_node") 
    {
        RCLCPP_INFO(this->get_logger(), "Nodo iniciado. Sistema de control y vibración ROS 2 nativo."); 
   
        suscripcion_laser_ = this->create_subscription<sensor_msgs::msg::LaserScan>(
            "/scan", 10, std::bind(&FrenoEmergenciaNode::laser_callback, this, std::placeholders::_1));

        suscripcion_teclado_ = this->create_subscription<geometry_msgs::msg::Twist>(
            "/mando_vel", 10, std::bind(&FrenoEmergenciaNode::teclado_callback, this, std::placeholders::_1));
        
        publicador_velocidad = this->create_publisher<geometry_msgs::msg::TwistStamped>("/cmd_vel", 10);
        
       
        publicador_vibracion_ = this->create_publisher<sensor_msgs::msg::JoyFeedback>("/joy/set_feedback", 10);
    }

private: 
    float distancia_actual_ = 10.0; 
    bool esta_frenando_ = false; 

    void laser_callback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
    {
        distancia_actual_ = msg->ranges[0];
    }

    void teclado_callback(const geometry_msgs::msg::Twist::SharedPtr msg)
    {
        geometry_msgs::msg::Twist vel_teclado = *msg; //la velocidad del joystick
        geometry_msgs::msg::TwistStamped orden_final;
        orden_final.header.stamp = this->now(); //como una fecha de caducidad
        
        if (distancia_actual_ <= 0.55 && vel_teclado.linear.x > 0.0) 
        {
            if (!esta_frenando_) //la primera vez que entramos, no estabamos frenando
            {
                RCLCPP_INFO(this->get_logger(), "¡Obstáculo a %.2fm! Frenando y Vibrando...", distancia_actual_);
                esta_frenando_ = true; 

                // mandamos el mensaje de vibracion
                sensor_msgs::msg::JoyFeedback motor_fuerte; 
                motor_fuerte.type = sensor_msgs::msg::JoyFeedback::TYPE_RUMBLE; 
                motor_fuerte.id = 0;                                            
                motor_fuerte.intensity = 1.0; 
                
                publicador_vibracion_->publish(motor_fuerte);
            }
        }
        else if (vel_teclado.linear.x <= 0.0 || distancia_actual_ > 0.60) 
        {
            if (esta_frenando_) 
            {
                RCLCPP_INFO(this->get_logger(), "Marcha atrás o peligro evitado. Apagando motores.");
                esta_frenando_ = false;
                
                sensor_msgs::msg::JoyFeedback motor_apagado; 
                motor_apagado.type = sensor_msgs::msg::JoyFeedback::TYPE_RUMBLE; 
                motor_apagado.id = 0;                                            
                motor_apagado.intensity = 0.0;
                
                publicador_vibracion_->publish(motor_apagado);
            }
        }

        if (esta_frenando_) 
        {
            publicador_velocidad->publish(orden_final); //orden final está a 0 de por sí
        }
        else 
        {
            orden_final.twist = vel_teclado; //le damos el valor de la velocidad del joystick
            publicador_velocidad->publish(orden_final);
        }
    }

    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr suscripcion_laser_;
    rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr publicador_velocidad;
    rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr suscripcion_teclado_;
    
    // ¡CORREGIDO! El anclaje del publicador
    rclcpp::Publisher<sensor_msgs::msg::JoyFeedback>::SharedPtr publicador_vibracion_;
};  

int main(int argc, char * argv[]) 
{
    rclcpp::init(argc, argv); 
    rclcpp::spin(std::make_shared<FrenoEmergenciaNode>());
    rclcpp::shutdown(); 
    return 0;
}