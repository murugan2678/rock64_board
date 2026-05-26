#include "mqtt.h"
#include "log.h"
#include "system_info.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>

#define ADDRESS  "zedbee.io" // "v4dev.zedbee.in:1883" //"v4dev.zedbee.in"	// "zedbee.io"	 // zedbee cloude name
#define CLIENTID "DEV_ZBDID02BA71834603"     //  "DEV_ZBDID02BA2CA259E4" 	// "DEV_ZBDID02BA2CA259E4"	// Device MAC ID
#define MQTT_USERNAME "DEV_BZHEZISEWY"  
#define MQTT_PASSWORD "UUOuKQvTSUtv" // "Yrzp62Nu20H0"

#define CMD_SUBSCRIBE_TOPIC "/BZHEZISEWY/device/ZBDID02BA71834603/cmds"
#define CMD_ACK_TOPIC "/BZHEZISEWY/device/ZBDID02BA71834603/msgs/Gateway/1/103"


#define QOS 0
#define TIMEOUT 10000L

#define DATA_STORE_FILE "mqtt_store_data.txt"	// store and forward
#define TEMP_STORE_FILE "tmp_store.txt"

int mqtt_store_active = 0;	//  0 = live publish, 1 = storing locally
int store_local = 0;		//  your existing flag
int store_enable = 0;

void deliveryCompleted(void *context, MQTTClient_deliveryToken dt) 
{
  printf("Message with token %d delivered\n", dt);
}

void connLostCb(void *context, char *cause) 
{
  printf("Connection lost: %s\n", cause ? cause : "unknown");
}

/* int subscribeCallbacks(void *context, char *topicName, int topicLen, MQTTClient_message *message) 
{
  printf("Message on topic %s: %s\n", topicName, (char *)message->payload);

  MQTTClient_freeMessage(&message);
  MQTTClient_free(topicName);
  return 1;
} */

int subscribeCallbacks(void *context, char *topicName, int topicLen, MQTTClient_message *message) 
{
  MQTTClient *client = (MQTTClient *)context;

  char payload[512] = {0};
  int payload_length = message->payloadlen;
  if (payload_length >= sizeof(payload))
  {
    payload_length = sizeof(payload) -1;
  }

  memcpy(payload, message->payload, payload_length);
  payload[payload_length] = '\0';

  /*char payload[512] = {0};
  int len = message->payloadlen;
  if (len >= (int)sizeof(payload) - 1) 
  {
    len = sizeof(payload) - 1;
  }

  memcpy(payload, message->payload, len);
  payload[len] = '\0'; */
  printf("Received cmds on topic %s : %s\n", topicName, payload);

  char corr_id[128] = {0};
  char cmd[128] = {0};
  char param[64] = {0};

  if (sscanf(payload, "%127[^,], %63[^,], %63s", corr_id, cmd, param) != 3)
  {
    //  if format is wrong, try to exact uuid and cmd 
    if (sscanf(payload, "%127[^,], %63s", corr_id, cmd) != 2)
    {
      strcpy(corr_id, "unknown");
      strcpy(cmd, "unknown");
    }
    param[0] = '\0';
  }


  if (strstr(payload, "rst") != NULL || strstr(payload, "1") != NULL)
  {
    printf("soft restart in pine board\n");


    // save reset reason 4 (bms soft restart)
    save_reset_reason(4);

    // Build the full structured ACK JSON
    char ack_json[512];
    snprintf(ack_json, sizeof(ack_json), "{\"corr_id\":\"%s\",\"ack\":1,\"reason\":\"\",\"device_id\":\"ZBDID02BAAA72DF0A\"}", corr_id);

    // Send the ACK
    int rc = MQTTClient_publish(*client, CMD_ACK_TOPIC, (int)strlen(ack_json), ack_json, QOS, 0, NULL);

    if (rc == MQTTCLIENT_SUCCESS)
    {
      printf("Send Ack : %s\n", ack_json);
    }
    else
    {
      printf("reboot failed\n");
    }


    /* syscing the file and then system reboot. BMS restar ON send 1 means system reboot */    
    sync();
    printf("++++++++++++++ before delay +++++++++++++\n");

    /* sleep 3 seconds, after reboot */ 
    sleep(3);

    printf("/////////////////   ***System Rebooting now...***   //////////////\n");

    /* sleep time after then system reboot */
    system("sudo reboot");
    // system("sudo /sbin/reboot");


  }
  //int cmd_exd = 0;

  /* if (strstr(payload, "rst") != NULL || strstr(payload, "1") != NULL)
  {
    printf("soft restart in pine board\n");

    const char *ack_json = "{\"ack\":1}";  */

    /* const char *device_id = "ZBDID02BAAA72DF0A";
    char ack_json[256];
    snprintf(ack_json, sizeof(ack_json), "{\"ack\":1,\"device_id\":\"%s\"}", device_id);

    MQTTClient_publish(*client, CMD_ACK_TOPIC, (int)strlen(ack_json), ack_json, QOS, 0, NULL); */

    // int rc = MQTTClient_publish(*client, CMD_ACK_TOPIC, (int)strlen(ack_json), ack_json, QOS, 0, NULL);
    
    //  Send ACK 
    //MQTT_Publish(*((MQTTClient *)context), CMD_ACK_TOPIC, strlen("ack"), "ack", QOS, 0);
   // MQTTClient_publish(*((MQTTClient*)context),  CMD_ACK_TOPIC, strlen("ack"), "ack", QOS, 0);
    //MQTTClient_publish(*client, CMD_ACK_TOPIC, (int)strlen(payload), ack_payload, QOS, 0, NULL);

    /* if (rc == MQTTCLIENT_SUCCESS)
    {
      printf("Send ACK :%s\n", ack_json);
    }
    else
    {
      printf("Fatiled to send Ack\n");
    }

    sync();
    sleep(3);
    system("sudo reboot");  // <stdlib.h>
   // cmd_exd = 1;
  } */

  /*if (cmd_exd == 1)
  {
    char ack_payload[128];
    snprintf(ack_payload, sizeof(ack_payload), "%s", payload);

    //MQTT_Publish(*((MQTTClient *)context), CMD_ACK_TOPIC, strlen("ack"), "ack", QOS, 0);
    // MQTTClient_publish(*((MQTTClient*)context),  CMD_ACK_TOPIC, strlen("ack"), "ack", QOS, 0);
    MQTTClient_publish(*client, CMD_ACK_TOPIC, (int)strlen(payload), ack_payload, QOS, 0, NULL);
    printf("Sent ACK : %s\n", ack_payload);
  } */

  MQTTClient_freeMessage(&message);
  MQTTClient_free(topicName);
  return 1;
}


void store_message(const char *topic, const char *payload) 
{
  printf("Attempting to store message\n");

  int fd = open(DATA_STORE_FILE, O_CREAT | O_WRONLY | O_APPEND, 0644);
  if (fd == -1)
  {
    fprintf(stderr, "store_message open failed: %s\n", strerror(errno));
    return;
  }

  FILE *fp = fdopen(fd, "a");
  if (!fp) 
  {
    fprintf(stderr, "store_message fdopen failed: %s\n", strerror(errno));
    close(fd);  
    return;
  }

  time_t now = time(NULL);   

  if (fprintf(fp, "%ld|%s|%s\n", now, topic, payload) < 0) 
  {
    fprintf(stderr, "store_message fprintf failed: %s\n", strerror(errno));
  }

  if (fclose(fp) != 0) 
  {
    fprintf(stderr, "store_message fclose failed: %s\n", strerror(errno));
  }
  else
  {
    // printf("Stored locally topic '%s': %s\n", topic, payload);
    printf("\033[38;5;98mStored locally topic\033[0m ""'\033[38;5;202m%s\033[0m': ""\033[38;5;226m%s\033[0m\n", topic, payload);
  }
}

void forward_stored_messages(MQTTClient *client) 
{
 //  printf("Attempting to forward stored messages\n");

  //  open the file for data store file
  int fd = open(DATA_STORE_FILE, O_RDONLY);
  if (fd == -1) 
  {
    printf("\n************ No stored messages to forward (file does not exist)*************\n\n");
    return;
  }
  
  FILE *fp = fdopen(fd, "r");
  if (!fp) 
  {
    fprintf(stderr, "*****forward_stored_messages fdopen failed: %s\n", strerror(errno));
    close(fd);
    return;
  }

  int temp_fd = open(TEMP_STORE_FILE, O_CREAT | O_WRONLY | O_TRUNC, 0644);
  if (temp_fd == -1) 
  {
    fprintf(stderr, "forward_stored_messages temp open failed: %s\n", strerror(errno));
    fclose(fp);
    return;
  }
 /* else 
  {
    printf("open the temp file success **********\n\n");
  } */

  FILE *temp_fp = fdopen(temp_fd, "w");
  if (!temp_fp) 
  {
    fprintf(stderr, "forward_stored_messages temp fdopen failed: %s\n", strerror(errno));
    fclose(fp);
    close(temp_fd);
    return;
  }

  char line[2048];   

  //  file insite write
  while (fgets(line, sizeof(line), fp)) 
  {
    char *saveptr;
    char *ts = strtok_r(line, "|", &saveptr);
    char *topic = strtok_r(NULL, "|", &saveptr);
    char *payload = strtok_r(NULL, "\n", &saveptr);
    if (!ts || !topic || !payload) 
    {
      fprintf(temp_fp, "%s", line);
      continue;
    }

    MQTTClient_message msg = MQTTClient_message_initializer;
    msg.payload = payload;
    msg.payloadlen = strlen(payload);
    msg.qos = QOS;
    msg.retained = 0;

    //  when mqtt connect failed that time publis data message printing
    int rc = MQTTClient_publishMessage(*client, topic, &msg, NULL);
    if (rc != MQTTCLIENT_SUCCESS) 
    {
      fprintf(temp_fp, "%s|%s|%s\n", ts, topic, payload);
      printf("Failed to forward stored message to topic '%s': %s\n\n", topic, payload);
    }
    else 
    {
      //****** after reconnect the mqtt connnect this data publish data ******//
      printf("*****Forwarded stored message to topic***** '%s': %s\n\n", topic, payload);  
      log_data("Forwared stored message topic '%s': %s\n", topic, payload);
    }
  }

  fclose(fp);    
  fclose(temp_fp);

  if (rename(TEMP_STORE_FILE, DATA_STORE_FILE) != 0) 
  {
    fprintf(stderr, "forward_stored_messages rename failed: %s\n", strerror(errno));
  }

}

//  Mqtt init
int MQTT_Init(MQTTClient *client) 
{
  int rc = MQTTClient_create(client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
  if (rc != MQTTCLIENT_SUCCESS) 
  {
    fprintf(stderr, "Failed to create MQTT client: %d %s\n", rc, MQTTClient_strerror(rc));
    return -1;
  }
  return 0;
}

//  Mqtt connect
int MQTT_Connect(MQTTClient *client, char *username, char *password) 
{
  if (*client == NULL)
  {
    fprintf(stderr, "Invalid MQTT client handle\n");
    return -1;
  }

  MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
  conn_opts.keepAliveInterval = 20;  // keep interval time
  conn_opts.cleansession = 1;  
  conn_opts.username = username;  // username
  conn_opts.password = password;  // password
  int rc;

 // if ((rc = MQTTClient_setCallbacks(*client, NULL, connLostCb, subscribeCallbacks, deliveryCompleted)) != MQTTCLIENT_SUCCESS) 
  if ((rc = MQTTClient_setCallbacks(*client, client, connLostCb, subscribeCallbacks, deliveryCompleted)) != MQTTCLIENT_SUCCESS)
  {
    fprintf(stderr, "Failed to set callbacks: %d %s\n", rc, MQTTClient_strerror(rc));
    return -1;
  }

  if ((rc = MQTTClient_connect(*client, &conn_opts)) != MQTTCLIENT_SUCCESS) 
  {
    fprintf(stderr, "=====> *** Failed to connect to MQTT broker *** <===== : %d (%s)\n", rc, MQTTClient_strerror(rc));
    return -1;
  }
  else
  {
    printf("MQTT connection success\n");

    // Subscribe to command  topic

    int sub_rc = MQTTClient_subscribe(*client, CMD_SUBSCRIBE_TOPIC, QOS);
    if (sub_rc != MQTTCLIENT_SUCCESS)
    {
       fprintf(stderr, "Failed to connect MQTT subscribe :%d %s\n", sub_rc, MQTTClient_strerror(sub_rc));      
    }

    /* else
    {
      printf("MQTT Subscribe command topic %s\n",CMD_SUBSCRIBE_TOPIC);
    } */

    // ** NEW: Ensure we're in live mode after connect **
    if (mqtt_store_active == 1)
    {
      mqtt_store_active = 0;
      printf("MQTT connected live mode active str = 0\n");
      log_data("MQTT connected live mode active str = 0\n");
    }     

    //  forwarding stored message after reconnect
    forward_stored_messages(client);


  }

  return 0;
}

void MQTT_Disconnect(MQTTClient *client) 
{
  if (*client != NULL)
  {
    int rc = MQTTClient_disconnect(*client, TIMEOUT);
    if (rc != MQTTCLIENT_SUCCESS)
    {
      fprintf(stderr, "Failed to disconnect Mqtt client: %d %s\n", rc, MQTTClient_strerror(rc));
    }
    else
    {
      printf("MQTT client disconnected successfully\n");
    }
  }

  //  MQTTClient_destroy(client);
}

int MQTT_Publish(MQTTClient *client, char *payload, char *topic) 
{
  // printf("Attempting to publish to topic '%s': %s\n", topic, payload);

  MQTTClient_message msg = MQTTClient_message_initializer;
  msg.payload = payload;
  msg.payloadlen = strlen(payload);
  msg.qos = QOS;
  msg.retained = 0;
  int rc;

  /* this function mqtt publish data */
  if ((rc = MQTTClient_publishMessage(*client, topic, &msg, NULL)) != MQTTCLIENT_SUCCESS) 
  {
    fprintf(stderr, "Publish failed: %d %s\n", rc, MQTTClient_strerror(rc));

    /* NEW: Turn ON store mode only if it was off  */
    /* mqtt store mode */

    printf("mqtt atore active %d\n", mqtt_store_active);
    if (mqtt_store_active == 0)
    {
      mqtt_store_active = 1;
      printf("MQTT down switched to store mode str = 1\n");
      log_data("MQTT connection lost store and forwared Enable");
    }


    //  Store message locally
    store_message(topic, payload);
    return -1;
  }
  else
  {
    // SUCCESS: We are live → turn off store mode if it was on
    if (mqtt_store_active == 1)
    {
      mqtt_store_active = 0;
      printf(">>> MQTT reconnected - switched to LIVE mode (str=0)\n");
      log_data("MQTT reconnected - store-and-forward DISABLED");
    }
  }


  /* else
  {
    // If we successfully publish and were in store mode, turn it OFF  

    if (mqtt_store_active == 1)
    {
      mqtt_store_active = 0;
      printf("MQTT recconected switched to store mode str = 0\n");
      log_data("MQTT recconected store and forward disable");
      
    }
  } */

  //else
 // {
    /* this print for mqtt publish data */
    //printf("Published to topic '%s': %s\n", topic, payload);
   // log_data("Published to topic '%s': %s\n", topic, payload);
  //} 
  return 0;
}

int MQTT_Reconnect(MQTTClient *client)
{
    // Optionally disconnect first if still connected
    MQTT_Disconnect(client);

    // Re-use the same credentials
    return MQTT_Connect(client, MQTT_USERNAME, MQTT_PASSWORD);
}


