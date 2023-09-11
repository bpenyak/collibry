/*
 * AWS IoT Device SDK for Embedded C 202108.00
 * Copyright (C) 2020 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */


/* Standard includes. */
#include "aws_mqtt_mngr.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Include Demo Config as the first non-system header. */
#include "core_mqtt.h"
#include "core_mqtt_state.h"
#include "core_mqtt_default_logging.h"

/* OpenSSL sockets transport implementation. */
#include "network_transport.h"

/*Include backoff algorithm header for retry logic.*/
#include "backoff_algorithm.h"

#include "logs.h"
#include "cmsis_os2.h"
#include "root_cert.h"
#include "client_cert.h"
#include "client_private_key.h"
#include "mqtt_subscription_manager.h"
#include "aws_data_mngr.h"

#define AWS_CERT_LENGHT CLI_BUFF_SIZE

#define AWS_MQTT_CLIENT "MQTT"

static aws_data_mngr_t rx_data = {0};

typedef enum
{
	AWS_MQTT_STATE_ERROR = 0,
	AWS_MQTT_STATE_INIT,
	AWS_MQTT_STATE_CONNECT,
	AWS_MQTT_STATE_DISCONNECT,
	AWS_MQTT_STATE_SUBSCRIBE,
	AWS_MQTT_STATE_PUBLISH,

} mqtt_state_t;

typedef enum MqttStatus
{
    MqttSuccess = 0,          /*!< @brief OTA MQTT interface success. */
    MqttPublishFailed = 0xa0, /*!< @brief Attempt to publish a MQTT message failed. */
    MqttSubscribeFailed,      /*!< @brief Failed to subscribe to a topic. */
    MqttUnsubscribeFailed     /*!< @brief Failed to unsubscribe from a topic. */
} MqttStatus_t;


/**
 * @brief Maximum number or retries to publish a message in case of failures.
 */
#define MQTT_PUBLISH_RETRY_MAX_ATTEMPS      ( 3U )
/**
 * @brief Keep a flag for indicating if the MQTT connection is alive.
 */
static bool mqttInited = false;
/**
 * @brief Network connection context used in this demo.
 */
static NetworkContext_t networkContext;
/**
 * @brief MQTT connection context used in this demo.
 */
static MQTTContext_t mqttContext;
/**
 * @brief Keep a flag for indicating if the MQTT connection is alive.
 */
static bool mqttSessionEstablished = false;

SemaphoreHandle_t mqtt_sem;

/**
 * @brief Length of MQTT server host name.
 */
#define AWS_IOT_ENDPOINT_LENGTH         ( ( uint16_t ) ( sizeof( AWS_IOT_ENDPOINT ) - 1 ) )

/**
 * @brief Length of client identifier.
 */
#define CLIENT_IDENTIFIER_LENGTH        ( ( uint16_t ) ( sizeof( CLIENT_IDENTIFIER ) - 1 ) )

/**
 * @brief ALPN (Application-Layer Protocol Negotiation) protocol name for AWS IoT MQTT.
 *
 * This will be used if the AWS_MQTT_PORT is configured as 443 for AWS IoT MQTT broker.
 * Please see more details about the ALPN protocol for AWS IoT MQTT endpoint
 * in the link below.
 * https://aws.amazon.com/blogs/iot/mqtt-with-tls-client-authentication-on-port-443-why-it-is-useful-and-how-it-works/
 */
#define AWS_IOT_MQTT_ALPN               "x-amzn-mqtt-ca"

/**
 * @brief Length of ALPN protocol name.
 */
#define AWS_IOT_MQTT_ALPN_LENGTH        ( ( uint16_t ) ( sizeof( AWS_IOT_MQTT_ALPN ) - 1 ) )

/**
 * @brief This is the ALPN (Application-Layer Protocol Negotiation) string
 * required by AWS IoT for password-based authentication using TCP port 443.
 */
#define AWS_IOT_PASSWORD_ALPN           "mqtt"

/**
 * @brief Length of password ALPN.
 */
#define AWS_IOT_PASSWORD_ALPN_LENGTH    ( ( uint16_t ) ( sizeof( AWS_IOT_PASSWORD_ALPN ) - 1 ) )


/**
 * @brief The maximum number of retries for connecting to server.
 */
#define CONNECTION_RETRY_MAX_ATTEMPTS            ( 5U )

/**
 * @brief The maximum back-off delay (in milliseconds) for retrying connection to server.
 */
#define CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS    ( 5000U )

/**
 * @brief The base back-off delay (in milliseconds) to use for connection retry attempts.
 */
#define CONNECTION_RETRY_BACKOFF_BASE_MS         ( 500U )

/**
 * @brief Timeout for receiving CONNACK packet in milli seconds.
 */
#define CONNACK_RECV_TIMEOUT_MS                  ( 1000U )


/**
 * @brief The maximum time interval in seconds which is allowed to elapse
 *  between two Control Packets.
 *
 *  It is the responsibility of the Client to ensure that the interval between
 *  Control Packets being sent does not exceed the this Keep Alive value. In the
 *  absence of sending any other Control Packets, the Client MUST send a
 *  PINGREQ Packet.
 */
#define MQTT_KEEP_ALIVE_INTERVAL_SECONDS    ( 60U )

/**
 * @brief The MQTT metrics string expected by AWS IoT.
 */
#define METRICS_STRING                      "?SDK=" OS_NAME "&Version=" OS_VERSION "&Platform=" HARDWARE_PLATFORM_NAME "&MQTTLib=" MQTT_LIB

/**
 * @brief The length of the MQTT metrics string expected by AWS IoT.
 */
#define METRICS_STRING_LENGTH               ( ( uint16_t ) ( sizeof( METRICS_STRING ) - 1 ) )


#ifdef CLIENT_USERNAME

/**
 * @brief Append the username with the metrics string if #CLIENT_USERNAME is defined.
 *
 * This is to support both metrics reporting and username/password based client
 * authentication by AWS IoT.
 */
    #define CLIENT_USERNAME_WITH_METRICS    CLIENT_USERNAME METRICS_STRING
#endif

/**
 * @brief The length of the outgoing publish records array used by the coreMQTT
 * library to track QoS > 0 packet ACKS for outgoing publishes.
 */
#define OUTGOING_PUBLISH_RECORD_LEN    ( 10U )

/**
 * @brief The length of the incoming publish records array used by the coreMQTT
 * library to track QoS > 0 packet ACKS for incoming publishes.
 */
#define INCOMING_PUBLISH_RECORD_LEN    ( 10U )


/*-----------------------------------------------------------*/

/**
 * @brief The network buffer must remain valid for the lifetime of the MQTT context.
 */
static uint8_t buffer[ NETWORK_BUFFER_SIZE ];

/**
 * @brief Array to track the outgoing publish records for outgoing publishes
 * with QoS > 0.
 *
 * This is passed into #MQTT_InitStatefulQoS to allow for QoS > 0.
 *
 */
static MQTTPubAckInfo_t pOutgoingPublishRecords[ OUTGOING_PUBLISH_RECORD_LEN ];

/**
 * @brief Array to track the incoming publish records for incoming publishes
 * with QoS > 0.
 *
 * This is passed into #MQTT_InitStatefulQoS to allow for QoS > 0.
 *
 */
static MQTTPubAckInfo_t pIncomingPublishRecords[ INCOMING_PUBLISH_RECORD_LEN ];

/**
 * @brief Static buffer for TLS Context Semaphore.
 */
static StaticSemaphore_t xTlsContextSemaphoreBuffer;

/*-----------------------------------------------------------*/

/**
 * @brief The random number generator to use for exponential backoff with
 * jitter retry logic.
 *
 * @return The generated random number.
 */
static uint32_t generateRandomNumber();

/**
 * @brief Initializes the MQTT library.
 *
 * @param[in] pMqttContext MQTT context pointer.
 * @param[in] pNetworkContext The network context pointer.
 *
 * @return EXIT_SUCCESS if the MQTT library is initialized;
 * EXIT_FAILURE otherwise.
 */
static int initializeMqtt( MQTTContext_t * pMqttContext,
                           NetworkContext_t * pNetworkContext );


/*-----------------------------------------------------------*/

static uint32_t generateRandomNumber()
{
    return( rand() );
}


static void mqttEventCallback( MQTTContext_t * pMqttContext,
                               MQTTPacketInfo_t * pPacketInfo,
                               MQTTDeserializedInfo_t * pDeserializedInfo )
{
    assert( pMqttContext != NULL );
    assert( pPacketInfo != NULL );
    assert( pDeserializedInfo != NULL );

    /* Handle incoming publish. The lower 4 bits of the publish packet
     * type is used for the dup, QoS, and retain flags. Hence masking
     * out the lower bits to check if the packet is publish. */
    if( ( pPacketInfo->type & 0xF0U ) == MQTT_PACKET_TYPE_PUBLISH )
    {
        assert( pDeserializedInfo->pPublishInfo != NULL );
        /* Handle incoming publish. */
        SubscriptionManager_DispatchHandler( pMqttContext, pDeserializedInfo->pPublishInfo );
    }
    else
    {
        /* Handle other packets. */
        switch( pPacketInfo->type )
        {
            case MQTT_PACKET_TYPE_SUBACK:
            	DBG_LOG(AWS_MQTT_CLIENT, "Received SUBACK.");
                break;

            case MQTT_PACKET_TYPE_UNSUBACK:
            	DBG_LOG(AWS_MQTT_CLIENT, "Received UNSUBACK.");
                break;

            case MQTT_PACKET_TYPE_PINGRESP:

                /* Nothing to be done from application as library handles
                 * PINGRESP. */
            	DBG_WRN(AWS_MQTT_CLIENT, "PINGRESP should not be handled by the application "
                           "callback when using MQTT_ProcessLoop.");
                break;

            case MQTT_PACKET_TYPE_PUBACK:
            	DBG_LOG(AWS_MQTT_CLIENT, "PUBACK received for packet id %u.",
                           pDeserializedInfo->packetIdentifier );
//                sem_post( &ackSemaphore );
                break;

            /* Any other packet type is invalid. */
            default:
            	DBG_ERR(AWS_MQTT_CLIENT, "Unknown packet type received:(%02x).",
                            pPacketInfo->type );
        }
    }
}

static int initializeMqtt( MQTTContext_t * pMqttContext,
                           NetworkContext_t * pNetworkContext )
{

    int returnStatus = EXIT_SUCCESS;
    MQTTStatus_t mqttStatus;
    MQTTFixedBuffer_t networkBuffer;
    TransportInterface_t transport = { 0 };

    assert( pMqttContext != NULL );
    assert( pNetworkContext != NULL );

    /* Fill in TransportInterface send and receive function pointers.
     * For this demo, TCP sockets are used to send and receive data
     * from network. Network context is SSL context for OpenSSL.*/
    transport.pNetworkContext = pNetworkContext;
    transport.send = espTlsTransportSend;
    transport.recv = espTlsTransportRecv;
    transport.writev = NULL;

    /* Fill the values for network buffer. */
    networkBuffer.pBuffer = buffer;
    networkBuffer.size = NETWORK_BUFFER_SIZE;

    /* Initialize MQTT library. */
    mqttStatus = MQTT_Init( pMqttContext,
                            &transport,
							xTaskGetTickCount,//getTimeFunction,
							mqttEventCallback,//eventCallback,
                            &networkBuffer );

    if( mqttStatus != MQTTSuccess )
    {
        returnStatus = EXIT_FAILURE;
        DBG_ERR(AWS_MQTT_CLIENT, "MQTT_Init failed: Status = %s.", MQTT_Status_strerror( mqttStatus ) );
    }
    else
    {
        mqttStatus = MQTT_InitStatefulQoS( pMqttContext,
                                           pOutgoingPublishRecords,
                                           OUTGOING_PUBLISH_RECORD_LEN,
                                           pIncomingPublishRecords,
                                           INCOMING_PUBLISH_RECORD_LEN );

        if( mqttStatus != MQTTSuccess )
        {
            returnStatus = EXIT_FAILURE;
            DBG_ERR(AWS_MQTT_CLIENT, "MQTT_InitStatefulQoS failed: Status = %s.", MQTT_Status_strerror( mqttStatus ) );
        }
    }

    return returnStatus;
}

bool mqtt_permission_init(void)
{
  bool status = false;

  mqtt_sem = xSemaphoreCreateMutex();
  if( mqtt_sem != NULL )
  {
    status = true;
  }
  return status;
}

bool mqtt_permission_take(void)
{
  bool status = false;
  if (NULL != mqtt_sem)
  {
    if (xSemaphoreTake( mqtt_sem, ( TickType_t ) portMAX_DELAY ) == pdTRUE)
    {
      status = true;
    }
    else
    {
      status = false;
    }
  }

  return status;
}

void mqtt_permission_release(void)
{
  if (NULL != mqtt_sem)
  {
    xSemaphoreGive( mqtt_sem );
  }
}

static int establish_mqtt_session( MQTTContext_t * pMqttContext )
{
    int returnStatus = EXIT_SUCCESS;
    MQTTStatus_t mqttStatus = MQTTBadParameter;
    MQTTConnectInfo_t connectInfo = { 0 };

    bool sessionPresent = false;

    if( pMqttContext == NULL )
    {
    	return -1;
    }

    /* Establish MQTT session by sending a CONNECT packet. */

    /* If #createCleanSession is true, start with a clean session
     * i.e. direct the MQTT broker to discard any previous session data.
     * If #createCleanSession is false, directs the broker to attempt to
     * reestablish a session which was already present. */
    connectInfo.cleanSession = true;

    /* The client identifier is used to uniquely identify this MQTT client to
     * the MQTT broker. In a production device the identifier can be something
     * unique, such as a device serial number. */
    connectInfo.pClientIdentifier = CLIENT_IDENTIFIER;
    connectInfo.clientIdentifierLength = CLIENT_IDENTIFIER_LENGTH;

    /* The maximum time interval in seconds which is allowed to elapse
     * between two Control Packets.
     * It is the responsibility of the Client to ensure that the interval between
     * Control Packets being sent does not exceed the this Keep Alive value. In the
     * absence of sending any other Control Packets, the Client MUST send a
     * PINGREQ Packet. */
    connectInfo.keepAliveSeconds = MQTT_KEEP_ALIVE_INTERVAL_SECONDS;

    /* Use the username and password for authentication, if they are defined.
     * Refer to the AWS IoT documentation below for details regarding client
     * authentication with a username and password.
     * https://docs.aws.amazon.com/iot/latest/developerguide/custom-authentication.html
     * An authorizer setup needs to be done, as mentioned in the above link, to use
     * username/password based client authentication.
     *
     * The username field is populated with voluntary metrics to AWS IoT.
     * The metrics collected by AWS IoT are the operating system, the operating
     * system's version, the hardware platform, and the MQTT Client library
     * information. These metrics help AWS IoT improve security and provide
     * better technical support.
     *
     * If client authentication is based on username/password in AWS IoT,
     * the metrics string is appended to the username to support both client
     * authentication and metrics collection. */
    #ifdef CLIENT_USERNAME
        connectInfo.pUserName = CLIENT_USERNAME_WITH_METRICS;
        connectInfo.userNameLength = strlen( CLIENT_USERNAME_WITH_METRICS );
        connectInfo.pPassword = CLIENT_PASSWORD;
        connectInfo.passwordLength = strlen( CLIENT_PASSWORD );
    #else
        connectInfo.pUserName = METRICS_STRING;
        connectInfo.userNameLength = METRICS_STRING_LENGTH;
        /* Password for authentication is not used. */
        connectInfo.pPassword = NULL;
        connectInfo.passwordLength = 0U;
    #endif /* ifdef CLIENT_USERNAME */

    if( mqtt_permission_take() == true )
    {
        /* Send MQTT CONNECT packet to broker. */
        mqttStatus = MQTT_Connect( pMqttContext, &connectInfo, NULL, CONNACK_RECV_TIMEOUT_MS, &sessionPresent );

        mqtt_permission_release();
    }
    else
    {
    	DBG_ERR(AWS_MQTT_CLIENT, "Failed to acquire mutex for executing MQTT_Connect");
    }

    if( mqttStatus != MQTTSuccess )
    {
        returnStatus = EXIT_FAILURE;
        DBG_ERR(AWS_MQTT_CLIENT, "Connection with MQTT broker failed.");
    }
    else
    {
    	DBG_LOG(AWS_MQTT_CLIENT, "MQTT connection successfully established with broker.");
    }

    return returnStatus;
}

static int connect_to_server_with_backoff_retries( NetworkContext_t * pNetworkContext )
{
    int returnStatus = EXIT_SUCCESS;
    BackoffAlgorithmStatus_t backoffAlgStatus = BackoffAlgorithmSuccess;
    TlsTransportStatus_t tlsStatus = TLS_TRANSPORT_SUCCESS;
    BackoffAlgorithmContext_t reconnectParams;
    pNetworkContext->pcHostname = AWS_IOT_ENDPOINT;
    pNetworkContext->xPort = AWS_MQTT_PORT;
    pNetworkContext->pxTls = NULL;
    pNetworkContext->xTlsContextSemaphore = xSemaphoreCreateMutexStatic(&xTlsContextSemaphoreBuffer);

    pNetworkContext->disableSni = 0;
    uint16_t nextRetryBackOff;

    /* Initialize credentials for establishing TLS session. */
    pNetworkContext->pcServerRootCA = root_cert;
    pNetworkContext->pcServerRootCASize = size_root_cert;
	pNetworkContext->pcClientCert = client_cert;
	pNetworkContext->pcClientCertSize = size_client_cert;
	pNetworkContext->pcClientKey = client_private_key;
	pNetworkContext->pcClientKeySize = size_client_private_key;

    /* AWS IoT requires devices to send the Server Name Indication (SNI)
     * extension to the Transport Layer Security (TLS) protocol and provide
     * the complete endpoint address in the host_name field. Details about
     * SNI for AWS IoT can be found in the link below.
     * https://docs.aws.amazon.com/iot/latest/developerguide/transport-security.html */

    if( AWS_MQTT_PORT == 443 )
    {
        /* Pass the ALPN protocol name depending on the port being used.
         * Please see more details about the ALPN protocol for the AWS IoT MQTT
         * endpoint in the link below.
         * https://aws.amazon.com/blogs/iot/mqtt-with-tls-client-authentication-on-port-443-why-it-is-useful-and-how-it-works/
         *
         * For username and password based authentication in AWS IoT,
         * #AWS_IOT_PASSWORD_ALPN is used. More details can be found in the
         * link below.
         * https://docs.aws.amazon.com/iot/latest/developerguide/custom-authentication.html
         */

        static const char * pcAlpnProtocols[] = { NULL, NULL };

        #ifdef CLIENT_USERNAME
            pcAlpnProtocols[0] = AWS_IOT_PASSWORD_ALPN;
        #else
            pcAlpnProtocols[0] = AWS_IOT_MQTT_ALPN;
        #endif

        pNetworkContext->pAlpnProtos = pcAlpnProtocols;
    } else {
        pNetworkContext->pAlpnProtos = NULL;
    }

    /* Initialize reconnect attempts and interval */
    BackoffAlgorithm_InitializeParams( &reconnectParams,
                                       CONNECTION_RETRY_BACKOFF_BASE_MS,
                                       CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS,
                                       CONNECTION_RETRY_MAX_ATTEMPTS );

    /* Attempt to connect to MQTT broker. If connection fails, retry after
     * a timeout. Timeout value will exponentially increase until maximum
     * attempts are reached.
     */
    do
    {
        /* Establish a TLS session with the MQTT broker. This example connects
         * to the MQTT broker as specified in AWS_IOT_ENDPOINT and AWS_MQTT_PORT
         * at the demo config header. */
        LogInfo( ( "Establishing a TLS session to %.*s:%d.",
                   AWS_IOT_ENDPOINT_LENGTH,
                   AWS_IOT_ENDPOINT,
                   AWS_MQTT_PORT ) );
        tlsStatus = xTlsConnect ( pNetworkContext );
        if( tlsStatus != TLS_TRANSPORT_SUCCESS )
        {
            /* Generate a random number and get back-off value (in milliseconds) for the next connection retry. */
            backoffAlgStatus = BackoffAlgorithm_GetNextBackoff( &reconnectParams, generateRandomNumber(), &nextRetryBackOff );

            if( backoffAlgStatus == BackoffAlgorithmRetriesExhausted )
            {
                LogError( ( "Connection to the broker failed, all attempts exhausted." ) );
                returnStatus = EXIT_FAILURE;
            }
            else if( backoffAlgStatus == BackoffAlgorithmSuccess )
            {
                LogWarn( ( "Connection to the broker failed. Retrying connection "
                           "after %hu ms backoff.",
                           ( unsigned short ) nextRetryBackOff ) );
                //Clock_SleepMs( nextRetryBackOff );
                vTaskDelay( nextRetryBackOff/portTICK_PERIOD_MS );
            }
        }
    } while( ( tlsStatus != TLS_TRANSPORT_SUCCESS ) && ( backoffAlgStatus == BackoffAlgorithmSuccess ) );

    return returnStatus;
}

static void mqtt_disconnect( void )
{
    /* Disconnect from broker. */
	DBG_LOG(AWS_MQTT_CLIENT, "Disconnecting the MQTT connection with %s.", AWS_IOT_ENDPOINT );

    if( mqttSessionEstablished == true )
    {
        if( mqtt_permission_take() == true )
        {
            /* Disconnect MQTT session. */
            MQTT_Disconnect( &mqttContext );

            /* Clear the mqtt session flag. */
            mqttSessionEstablished = false;

            mqtt_permission_release();
        }
        else
        {
        	DBG_ERR(AWS_MQTT_CLIENT, "Failed to acquire mutex to execute MQTT_Disconnect");
        }
    }
    else
    {
    	DBG_ERR(AWS_MQTT_CLIENT, "MQTT already disconnected." );
    }

    /* End TLS session, then close TCP connection. */
    ( void ) xTlsDisconnect( &networkContext );
}

static int establishConnection( void )
{
    int returnStatus = EXIT_FAILURE;

    /* Attempt to connect to the MQTT broker. If connection fails, retry after
     * a timeout. Timeout value will be exponentially increased till the maximum
     * attempts are reached or maximum timeout value is reached. The function
     * returns EXIT_FAILURE if the TCP connection cannot be established to
     * broker after configured number of attempts. */
    returnStatus = connect_to_server_with_backoff_retries( &networkContext );

    if( returnStatus != EXIT_SUCCESS )
    {
        /* Log error to indicate connection failure. */
    	DBG_ERR(AWS_MQTT_CLIENT, "Failed to connect to MQTT broker %.*s.",
                    AWS_IOT_ENDPOINT_LENGTH,
                    AWS_IOT_ENDPOINT );
    }
    else
    {
        /* Establish MQTT session on top of TCP+TLS connection. */
    	DBG_LOG(AWS_MQTT_CLIENT, "Creating an MQTT connection to %.*s.",
                   AWS_IOT_ENDPOINT_LENGTH,
                   AWS_IOT_ENDPOINT );

        /* Sends an MQTT Connect packet using the established TLS session,
         * then waits for connection acknowledgment (CONNACK) packet. */
        returnStatus = establish_mqtt_session( &mqttContext );

        if( returnStatus != EXIT_SUCCESS )
        {
        	DBG_ERR(AWS_MQTT_CLIENT, "Failed creating an MQTT connection to %.*s.",
                        AWS_IOT_ENDPOINT_LENGTH,
                        AWS_IOT_ENDPOINT );
        }
        else
        {
        	DBG_LOG(AWS_MQTT_CLIENT, "Success creating MQTT connection to %.*s.",
                        AWS_IOT_ENDPOINT_LENGTH,
                        AWS_IOT_ENDPOINT );

            mqttSessionEstablished = true;
        }
    }

    return returnStatus;
}

static void mqttDataCallback( MQTTContext_t * pContext,
                              MQTTPublishInfo_t * pPublishInfo )
{
    assert( pPublishInfo != NULL );
    assert( pContext != NULL );

    ( void ) pContext;
    
    DBG_WRN(AWS_MQTT_CLIENT, "Received message callback, size = %d.",pPublishInfo->payloadLength);
    
    memset(&rx_data, 0, sizeof(aws_data_mngr_t));
    
    if (RV_SUCCESS == aws_data_mngr_check_topic_name(pPublishInfo->pTopicName))
    {
      memcpy(&rx_data.topic_name, pPublishInfo->pTopicName, pPublishInfo->topicNameLength);
      rx_data.topic_name_length = pPublishInfo->topicNameLength;
      memcpy(&rx_data.payload, pPublishInfo->pPayload, pPublishInfo->payloadLength);
      rx_data.payload_length = pPublishInfo->payloadLength;
      aws_data_set_to_queue(rx_data);
    }
    
    //"Received message callback, data = %s.",
		//pPublishInfo->payloadLength);//,
		//pPublishInfo->pPayload);
}

static void registerSubscriptionManagerCallback( const char * pTopicFilter,
                                                 uint16_t topicFilterLength )
{
    bool isMatch = false;
    MQTTStatus_t mqttStatus = MQTTSuccess;
    SubscriptionManagerStatus_t subscriptionStatus = SUBSCRIPTION_MANAGER_SUCCESS;

    uint16_t index = 0U;

    /* For suppressing compiler-warning: unused variable. */
    ( void ) mqttStatus;

    /* Lookup table for message string. */
    static const char * const pWildCardTopicFilters[] = {MQTT_EXAMPLE_FILTER_TOPIC"/#"};

    /* Match the input topic filter against the wild-card pattern of topics filters
    * relevant for the Update service to determine the type of topic filter. */
    for( ; index < 1; index++ )
    {
        mqttStatus = MQTT_MatchTopic( pTopicFilter,
                                      topicFilterLength,
                                      pWildCardTopicFilters[ index ],
                                      strlen( pWildCardTopicFilters[ index ] ),
                                      &isMatch );
    	mqttStatus = MQTTSuccess;

        assert( mqttStatus == MQTTSuccess );

        if( isMatch )
        {
            /* Register callback to subscription manager. */
            subscriptionStatus = SubscriptionManager_RegisterCallback( pWildCardTopicFilters[ index ],
                                                                       strlen( pWildCardTopicFilters[ index ] ),
																	   mqttDataCallback );

            if( subscriptionStatus != SUBSCRIPTION_MANAGER_SUCCESS )
            {
            	DBG_WRN(AWS_MQTT_CLIENT, "Failed to register a callback to subscription manager with error = %d.",
                           subscriptionStatus );
            }

            break;
        }
    }
}

static MqttStatus_t mqttPublish( const char * const pacTopic,
                                    uint16_t topicLen,
                                    const char * pMsg,
                                    uint32_t msgSize,
                                    uint8_t qos )
{
    MqttStatus_t ret = MqttSuccess;

    MQTTStatus_t mqttStatus = MQTTBadParameter;
    MQTTPublishInfo_t publishInfo = { 0 };
    MQTTContext_t * pMqttContext = &mqttContext;
    BackoffAlgorithmStatus_t backoffAlgStatus = BackoffAlgorithmSuccess;
    BackoffAlgorithmContext_t reconnectParams;
    uint16_t nextRetryBackOff;


    /* Initialize reconnect attempts and interval */
    BackoffAlgorithm_InitializeParams( &reconnectParams,
                                       CONNECTION_RETRY_BACKOFF_BASE_MS,
                                       CONNECTION_RETRY_MAX_BACKOFF_DELAY_MS,
                                       MQTT_PUBLISH_RETRY_MAX_ATTEMPS );

    /* Set the required publish parameters. */
    publishInfo.pTopicName = pacTopic;
    publishInfo.topicNameLength = topicLen;
    publishInfo.qos = qos;
    publishInfo.pPayload = pMsg;
    publishInfo.payloadLength = msgSize;

    if( mqtt_permission_take() == true )
    {
        do
        {
            mqttStatus = MQTT_Publish( pMqttContext,
                                       &publishInfo,
                                       MQTT_GetPacketId( pMqttContext ) );

            if( qos == 1 )
            {
                /* Loop to receive packet from transport interface. */
                mqttStatus = MQTT_ReceiveLoop( &mqttContext );
            }

            if( mqttStatus != MQTTSuccess )
            {
                /* Generate a random number and get back-off value (in milliseconds) for the next connection retry. */
                backoffAlgStatus = BackoffAlgorithm_GetNextBackoff( &reconnectParams, generateRandomNumber(), &nextRetryBackOff );

                if( backoffAlgStatus == BackoffAlgorithmRetriesExhausted )
                {
                	DBG_ERR(AWS_MQTT_CLIENT,"Publish failed, all attempts exhausted." );
                }
                else if( backoffAlgStatus == BackoffAlgorithmSuccess )
                {
                	DBG_WRN(AWS_MQTT_CLIENT,"Publish failed. Retrying connection "
                               "after %hu ms backoff.",
                               ( unsigned short ) nextRetryBackOff );
                    vTaskDelay( nextRetryBackOff/portTICK_PERIOD_MS );
                }
            }
        } while( ( mqttStatus != MQTTSuccess ) && ( backoffAlgStatus == BackoffAlgorithmSuccess ) );

        mqtt_permission_release();
    }
    else
    {
    	DBG_ERR(AWS_MQTT_CLIENT,"Failed to acquire mqtt mutex for executing MQTT_Publish"
                    ",errno=%s",
                    strerror( errno ));
    }

    if( mqttStatus != MQTTSuccess )
    {
    	DBG_ERR(AWS_MQTT_CLIENT,"Failed to send PUBLISH packet to broker with error = %u.", mqttStatus );

        ret = MqttPublishFailed;
    }
    else
    {
    	DBG_LOG(AWS_MQTT_CLIENT, "Sent PUBLISH packet to broker %.*s to broker.",
                   topicLen,
                   pacTopic );
    }

    return ret;
}

static MqttStatus_t mqttSubscribe( const char * pTopicFilter,
                                      uint16_t topicFilterLength,
                                      uint8_t qos )
{
    MqttStatus_t otaRet = MqttSuccess;

    MQTTStatus_t mqttStatus = MQTTBadParameter;
    MQTTContext_t * pMqttContext = &mqttContext;
    MQTTSubscribeInfo_t pSubscriptionList[ 1 ];

    assert( pMqttContext != NULL );
    assert( pTopicFilter != NULL );
    assert( topicFilterLength > 0 );

    ( void ) qos;

    /* Start with everything at 0. */
    ( void ) memset( ( void * ) pSubscriptionList, 0x00, sizeof( pSubscriptionList ) );

    /* Set the topic and topic length. */
    pSubscriptionList[ 0 ].pTopicFilter = pTopicFilter;
    pSubscriptionList[ 0 ].topicFilterLength = topicFilterLength;

    if( mqtt_permission_take() == true )
    {
        /* Send SUBSCRIBE packet. */
        mqttStatus = MQTT_Subscribe( pMqttContext,
                                     pSubscriptionList,
                                     sizeof( pSubscriptionList ) / sizeof( MQTTSubscribeInfo_t ),
                                     MQTT_GetPacketId( pMqttContext ) );

        mqtt_permission_release();
    }
    else
    {
    	DBG_ERR(AWS_MQTT_CLIENT, "Failed to acquire mqtt mutex for executing MQTT_Subscribe"
                    ",errno=%s",
                    strerror( errno ) );
    }

    if( mqttStatus != MQTTSuccess )
    {
    	DBG_ERR(AWS_MQTT_CLIENT, "Failed to send SUBSCRIBE packet to broker with error = %u.",
                    mqttStatus );

        otaRet = MqttSubscribeFailed;
    }
    else
    {
    	DBG_LOG(AWS_MQTT_CLIENT,  "SUBSCRIBE topic %.*s to broker.",
                   topicFilterLength,
                   pTopicFilter );

      registerSubscriptionManagerCallback( pTopicFilter, topicFilterLength );
    }

    return otaRet;
}


void mqtt_loop(void)
{

    static bool mqttMutexInitialized = false;

    if(mqttMutexInitialized != true)
    {
    	if( mqtt_permission_init() == true)
		{
			mqttMutexInitialized = true;
		}
		else
		{
			DBG_ERR(AWS_MQTT_CLIENT, "Failed to initialize mutex for mqtt apis");
			for(;;)
			{
				//something wrong with initialize mutex.
			}
		}
    }

    if((mqttInited != true) &&  (mqttMutexInitialized == true))
    {
		/* Initialize MQTT library. Initialization of the MQTT library needs to be
		 * done only once in this demo. */
		initializeMqtt( &mqttContext, &networkContext );
    }

    if( (mqttSessionEstablished != true) && (mqttMutexInitialized == true))
    {
        /* Connect to MQTT broker and create MQTT connection. */
        if( EXIT_SUCCESS == establishConnection() )
        {
        	DBG_LOG(AWS_MQTT_CLIENT, "MQTT connection is Success !");

          MqttStatus_t mqtt_status = mqttSubscribe( MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC, strlen(MQTT_COMMAND_SET_DATA_SUBSCRIBE_TOPIC), 0);

        	DBG_LOG(AWS_MQTT_CLIENT, "GET Subscribe status = %d", mqtt_status);

        }
        else
        {
        	DBG_ERR(AWS_MQTT_CLIENT, "MQTT connection is FAILED !");
        }
    }

    if(( mqttSessionEstablished == true) &&  (mqttMutexInitialized == true))
	{
        MQTTStatus_t mqttStatus = MQTTBadParameter;

        /* Acquire the mqtt mutex lock. */
        if( mqtt_permission_take() == true )
        {
            /* Loop to receive packet from transport interface. */
            mqttStatus = MQTT_ProcessLoop( &mqttContext );

            mqtt_permission_release();
        }
        else
        {
        	DBG_ERR(AWS_MQTT_CLIENT, "Failed to acquire mutex to execute process loop");
        }

		if( ( mqttStatus == MQTTSuccess ) || ( mqttStatus == MQTTNeedMoreBytes ) )
		{
#if NETWORK_DEBUG_LOGS
            DBG_LOG(AWS_MQTT_CLIENT, "MQTT in progress");
#endif
		}
		else
		{
			DBG_ERR(AWS_MQTT_CLIENT, "MQTT ERROR get data");
			mqtt_disconnect();
		}
	}
}

// This is test data. will be removed later
// In case of huge buffers it should be declared in global memory to avoid stackoverflow
static const char mqtt_test_send_data[] = {
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
"11111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111111\r\n"
};

void test_periodic_send_data(void)
{
	if(mqttSessionEstablished == true)
	{                             
		uint32_t size_data_send = strlen(mqtt_test_send_data);

		DBG_LOG(AWS_MQTT_CLIENT, "Publish message with len %d", size_data_send);

		MqttStatus_t mqtt_status = mqttPublish( MQTT_EXAMPLE_PUBLISH_TOPIC, strlen(MQTT_EXAMPLE_PUBLISH_TOPIC), mqtt_test_send_data, size_data_send, 0 );

		DBG_LOG(AWS_MQTT_CLIENT, "Get Publish status = %d", mqtt_status);
	}
}

bool mqtt_send_data(const char * const pacTopic, uint16_t topicLen, const char * pMsg, uint32_t msgSize)
{
	bool ret_val = false;

	if (mqttSessionEstablished == true)
	{
		DBG_LOG(AWS_MQTT_CLIENT, "Publish message %s", pacTopic);

		MqttStatus_t mqtt_status = mqttPublish( pacTopic, topicLen, pMsg, msgSize, 0 );

		DBG_LOG(AWS_MQTT_CLIENT, "Get Publish status = %d", mqtt_status);

		if ( MqttSuccess == mqtt_status)
		{
			ret_val = true;
		}
	}
	else
	{
		DBG_ERR(AWS_MQTT_CLIENT, "Connect to broker before Publish msg.");
	}

	return ret_val;
}

__attribute__((section("sdram_block"))) unsigned char sdram_client_cert[AWS_CERT_LENGHT] = {0};
__attribute__((section("sdram_block"))) unsigned char sdram_root_cert_auth[AWS_CERT_LENGHT] = {0};
__attribute__((section("sdram_block"))) unsigned char sdram_client_key[AWS_CERT_LENGHT] = {0};

unsigned char* avs_get_sdram_sert_pntr(cli_mngr_mode_t cert_type)
{
  switch (cert_type)
  {
  case CLI_UCC_MODE:
      return sdram_client_cert;
    break;

  case CLI_URC_MODE:
      return sdram_root_cert_auth;
    break;

  case CLI_UPK_MODE:
      return sdram_client_key;
    break;

  default:
    break;
  }
}


RV_t aws_upload_cert_from_flash(cli_mngr_mode_t cert_type)
{
  RV_t status = RV_FAILURE;
  
  switch (cert_type)
  {
  case CLI_UCC_MODE:
    status = qspi_mngr_get_data((uint8_t *)sdram_client_cert, FLASH_ADDR_CLIENT_CERT, AWS_CERT_LENGHT); 

    if (RV_SUCCESS == status)
    {
      if (RV_SUCCESS == cli_cert_validator((uint8_t*)sdram_client_cert))
      {
        status = RV_SUCCESS;
      }
      else
      {
        status = RV_FAILURE;
      }
    }   
    break;

  case CLI_URC_MODE:
    status = qspi_mngr_get_data((uint8_t *)sdram_root_cert_auth, FLASH_ADDR_ROOT_CERT, AWS_CERT_LENGHT); 

    if (RV_SUCCESS == status)
    {
      if (RV_SUCCESS == cli_cert_validator((uint8_t*)sdram_root_cert_auth))
      {
        status = RV_SUCCESS;
      }
      else
      {
        status = RV_FAILURE;
      }
    } 
    break;

  case CLI_UPK_MODE:
    status = qspi_mngr_get_data((uint8_t *)sdram_client_key, FLASH_ADDR_PRIVATE_KEY, AWS_CERT_LENGHT); 

    if (RV_SUCCESS == status)
    {
      if (RV_SUCCESS == cli_cert_validator((uint8_t*)sdram_client_key))
      {
        status = RV_SUCCESS;
      }
      else
      {
        status = RV_FAILURE;
      }
    } 
    break;

  default:
    break;
  }
  
  return status;

}
