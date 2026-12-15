//
// Created by aedua on 11/26/2026.
//
// src/SerialCommandTask.h
#ifndef DRONE_IN_A_BOX_SERIALCOMMANDTASK_H
#define DRONE_IN_A_BOX_SERIALCOMMANDTASK_H

#include <Arduino.h>
#include "AbstractTask.h"
#include "CommandParser.h"
#include "HangarBlackBoard.h"
#include "OverridableEnvSensor.h"
#include "OverridablePresenceSensor.h"
#include "codec/ProtocolStrings.h"

// Local maintenance interface: reads commands from the serial port
// and applies them to the blackboard and to the overridable sensors.
class SerialCommandTask : public AbstractTask {
public:
    SerialCommandTask(HangarBlackBoard& bb,
                      OverridableEnvSensor& envSensor,
                      OverridablePresenceSensor& presenceSensor)
        : bb(bb), envSensor(envSensor), presenceSensor(presenceSensor) {}

    void tick() override {
        // read only what has already arrived: never wait
        while (Serial.available() > 0) {
            const char c = Serial.read();

            if (c == '\n' || c == '\r') {
                if (overflow) {
                    Serial.println("? line too long");
                } else if (length > 0) {
                    line[length] = '\0';
                    execute(CommandParser::parse(line));
                }
                length = 0;
                overflow = false;
            } else if (length < LINE_SIZE - 1) {
                line[length++] = c;
            } else {
                overflow = true;   // discard the rest of the line
            }
        }
    }

private:
    void execute(const Command& command) {
        switch (command.type) {
            case CommandType::HELP:
                printHelp();
                break;

            case CommandType::STATUS:
                printStatus();
                break;

            case CommandType::DOOR_OPEN:
                bb.setDoorCommand(DoorCommand::OPEN_DOOR);
                Serial.println("> door command: OPEN");
                break;

            case CommandType::DOOR_CLOSE:
                bb.setDoorCommand(DoorCommand::CLOSE_DOOR);
                Serial.println("> door command: CLOSE");
                break;

            case CommandType::ENV_FORCE:
                envSensor.force(command.args[0], command.args[1]);
                Serial.print("> environment forced to ");
                Serial.print(command.args[0]);
                Serial.print(" C, ");
                Serial.print(command.args[1]);
                Serial.println(" %");
                break;

            case CommandType::ENV_REAL:
                envSensor.clear();
                Serial.println("> environment: real sensor");
                break;

            case CommandType::PRESENCE_FORCE:
                presenceSensor.force(command.args[0] == 1);
                Serial.print("> presence forced to ");
                Serial.println(command.args[0] == 1 ? "present" : "absent");
                break;

            case CommandType::PRESENCE_REAL:
                presenceSensor.clear();
                Serial.println("> presence: real sensor");
                break;

            case CommandType::INVALID:
                Serial.println("? unknown command, type 'help'");
                break;
        }
    }

    static void printHelp() {
        Serial.println("Commands:");
        Serial.println("  help                  this list");
        Serial.println("  status                print the hangar state");
        Serial.println("  door open|close       set the door command");
        Serial.println("  env <temp> <hum>      force the environment reading");
        Serial.println("  env real              use the real environment sensor");
        Serial.println("  presence on|off       force the presence sensor");
        Serial.println("  presence real         use the real presence sensor");
    }

    void printStatus() {
        Serial.print("hangar: ");
        Serial.println(toString(bb.getHangarState()));

        Serial.print("door: ");
        Serial.print(toString(bb.getDoorState()));
        Serial.print(", ");
        Serial.print(bb.getDoorPosition());
        Serial.println(" %");

        Serial.print("environment: ");
        Serial.print(bb.getTemperature());
        Serial.print(" C, ");
        Serial.print(bb.getHumidity());
        Serial.print(" %, ");
        Serial.println(bb.isEnvOk() ? "safe" : "unsafe");

        Serial.print("drone detected: ");
        Serial.println(bb.isDroneDetected() ? "yes" : "no");
    }

    static const int LINE_SIZE = 64;

    HangarBlackBoard& bb;
    OverridableEnvSensor& envSensor;
    OverridablePresenceSensor& presenceSensor;

    char line[LINE_SIZE] = {};
    int length = 0;
    bool overflow = false;
};

#endif //DRONE_IN_A_BOX_SERIALCOMMANDTASK_H