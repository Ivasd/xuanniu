#include "damiao.h"
#include "unistd.h"
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstring>
#include <nlohmann/json.hpp>
#include <linux/input.h>
#include <fcntl.h>

#include "tools/plotter.hpp"


damiao::Motor M1(damiao::DM4310, 0x01, 0x11);
std::shared_ptr<SerialPort> serial;
damiao::Motor_Control dm(serial);
tools::Plotter plotter;

volatile sig_atomic_t g_running = 1;
void sigint_handler(int) { g_running = 0; }

const char* GAMEPAD_DEVICE = "/dev/input/event22";
const float MAX_SPEED = 10.0f;    // max motor speed at full joystick (rad/s)
const float MAX_TORQUE = 1.0f;    // max feedforward torque

int main(int argc, char *argv[])
{
    serial = std::make_shared<SerialPort>("/dev/ttyACM0", B921600);
    dm = damiao::Motor_Control(serial);
    dm.addMotor(&M1);
    dm.disable(M1);
    signal(SIGINT, sigint_handler);

    if (dm.switchControlMode(M1, damiao::MIT_MODE))
        std::cout << "Switch to MIT_MODE Success" << std::endl;

    dm.enable(M1);
    sleep(1);

    dm.set_zero_position(M1);
    dm.refresh_motor_status(M1);
    float zero_pos = M1.Get_Position();

    // Open gamepad
    int js_fd = open(GAMEPAD_DEVICE, O_RDONLY | O_NONBLOCK);
    if (js_fd < 0) {
        std::cerr << "Failed to open gamepad " << GAMEPAD_DEVICE << std::endl;
        return 1;
    }

    std::cout << "Zero position: " << zero_pos << std::endl;
    std::cout << "Gamepad opened: " << GAMEPAD_DEVICE << std::endl;
    std::cout << "Joystick forward -> CW, backward -> CCW. Ctrl+C to exit." << std::endl;

    float joy_y = 0.0f;  // normalized: +1 forward, -1 backward

    while (g_running)
    {
        // Read gamepad events (non-blocking)
        struct input_event ev;
        while (read(js_fd, &ev, sizeof(ev)) == sizeof(ev)) {
            if (ev.type == EV_ABS && ev.code == ABS_Y) {
                joy_y = -(ev.value - 128.0f) / 128.0f;  // PS: 0-255 range, 128=center
            }
        }

        // Dead zone
        if (std::abs(joy_y) < 0.05f) joy_y = 0.0f;

        float target_vel = joy_y * MAX_SPEED;
        float torque = joy_y * MAX_TORQUE;  // signed, |torque| <= 2

        std::cout << "\rjoy: " << joy_y << "  vel: " << target_vel << "  torque: " << torque << "  " << std::flush;

        dm.control_mit(M1, 0, 0.5, 0, target_vel, torque);
        dm.refresh_motor_status(M1);

        float vel = M1.Get_Velocity();
        float tau = M1.Get_tau();

        nlohmann::json data;
        data["vel"] = vel;
        data["tau"] = tau;
        data["joy"] = joy_y;
        data["cmd_vel"] = target_vel;
        data["cmd_torque"] = torque;

        plotter.plot(data);

        usleep(20000);  // 50Hz loop
    }

    close(js_fd);
    dm.disable(M1);
    dm.disable(M1);
    dm.disable(M1);
    dm.disable(M1);
    dm.disable(M1);
    dm.disable(M1);
    std::cout << "Motor disabled, exiting..." << std::endl;
    return 0;
}
