// mqtt_config.h — seed values (copied once into NVS if empty)
// Copy to mqtt_config.h locally. Do NOT commit real passwords.
#ifndef MQTT_CONFIG_H
#define MQTT_CONFIG_H

#ifndef MQTT_HOST
#define MQTT_HOST "127.0.0.1"
#endif

#ifndef MQTT_PORT
#define MQTT_PORT 8883
#endif

#ifndef MQTT_USER
#define MQTT_USER "thermia"
#endif

#ifndef MQTT_PASSWORD
#define MQTT_PASSWORD "YOUR_MQTT_PASSWORD"
#endif

#ifndef MQTT_CLIENT_ID_PREFIX
#define MQTT_CLIENT_ID_PREFIX "ItecTab5"
#endif

#ifndef MQTT_TLS_INSECURE
#define MQTT_TLS_INSECURE 1
#endif

/** Topic root for Phase A sniff (not windmi/). */
#ifndef MQTT_BASE
#define MQTT_BASE "thermia"
#endif

#define MQTT_TOPIC_RS485_SNIFF        MQTT_BASE "/rs485/sniff"
#define MQTT_TOPIC_RS485_SNIFF_META   MQTT_BASE "/rs485/sniff/meta"
#define MQTT_TOPIC_RS485_MODE         MQTT_BASE "/rs485/mode"
#define MQTT_TOPIC_RS485_AVAILABILITY MQTT_BASE "/rs485/availability"
#define MQTT_TOPIC_RS485_CMD_MODE     MQTT_BASE "/rs485/cmd/mode"

#endif
