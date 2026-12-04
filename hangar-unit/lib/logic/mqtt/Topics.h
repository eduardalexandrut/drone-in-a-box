//
// Created by aedua on 12/4/2026.
//

#ifndef DRONE_IN_A_BOX_TOPICS_H
#define DRONE_IN_A_BOX_TOPICS_H

// MQTT topics of the protocol: dib/<device>/<kind>

// published by the hangar
const char* const TOPIC_HANGAR_STATE = "dib/hangar/state";
const char* const TOPIC_HANGAR_DOOR = "dib/hangar/door";
const char* const TOPIC_HANGAR_ENVIRONMENT = "dib/hangar/environment";
const char* const TOPIC_HANGAR_RESPONSE = "dib/hangar/response";
const char* const TOPIC_HANGAR_CMD_REPLY = "dib/hangar/cmd-reply";
const char* const TOPIC_HANGAR_STATUS = "dib/hangar/status";

// published by the drone, received by the hangar
const char* const TOPIC_DRONE_STATE = "dib/drone/state";
const char* const TOPIC_DRONE_REQUEST = "dib/drone/request";
const char* const TOPIC_DRONE_STATUS = "dib/drone/status";

// published by the control unit, received by the hangar
const char* const TOPIC_CMD_HANGAR = "dib/cmd/hangar";

#endif //DRONE_IN_A_BOX_TOPICS_H
