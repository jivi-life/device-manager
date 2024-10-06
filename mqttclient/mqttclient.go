package mqttclient

import (
	"encoding/json"
	"log"
	"os"
	"strings"
	"sync"
	"time"

	mqtt "github.com/eclipse/paho.mqtt.golang"
)

var (
	client mqtt.Client
	once   sync.Once
)

// GetMQTTClient returns a singleton instance of the MQTT client.
func GetMQTTClient(broker, clientID string) mqtt.Client {
	once.Do(func() {
		opts := mqtt.NewClientOptions().AddBroker(broker)
		opts.SetClientID(clientID)
		opts.SetDefaultPublishHandler(receivedDefaultMessage)
		opts.OnConnect = connected
		opts.OnConnectionLost = lostConnect

		client = mqtt.NewClient(opts)
		if token := client.Connect(); token.Wait() && token.Error() != nil {
			panic(token.Error())
		}
	})
	return client
}

func connected(client mqtt.Client) {
	log.Println("Connected")
	startZigbee2mqtt()
	startJibiMqtt()
}

func lostConnect(client mqtt.Client, err error) {
	log.Println("Connect lost: ", err)
}

// 메세지 발행.
//
// go routine 으로 실행됨, publishMessage() 호출하면 메세지 발행이 끝나기 전에 다음 코드가 실행될 수 있음.
func publishMessage(topic string, payload interface{}) {
	go func() {
		if rtn, err := _publishMessage(topic, 1, false, payload); rtn {
			log.Printf("Published message. topic = %s", topic)
		} else {
			log.Printf("Failed to publish message. topic = %s, payload = %v, err = %v", topic, payload, err)
		}
	}()
}

// 브로커에서 최신의 메시지를 저장하고 있다가 구독하는 클라이언트에게 최신의 메세지를 전달함.
//
// Retained = true 로 메시지 발행.
func publishMessageRetained(topic string, payload interface{}) {
	go func() {
		if rtn, err := _publishMessage(topic, 1, true, payload); rtn {
			log.Printf("Published retained message. topic = %s", topic)
		} else {
			log.Printf("Failed to publish retained message. topic = %s, payload = %v, err = %v", topic, payload, err)
		}
	}()
}

func _publishMessage(topic string, qos byte, retained bool, payload interface{}) (bool, error) {
	_payload, err := json.Marshal(payload)
	if err != nil {
		return false, err
	}

	token := client.Publish(topic, qos, retained, _payload)
	if token.WaitTimeout(5*time.Second) && token.Error() == nil {
		return true, nil
	} else {
		return false, token.Error()
	}
}

// Topic 구독하기.
//
//	'+' : 하위 단계 하나만 포함하는 topic
//	'#' : 하위 단계 모두를 포함하는 topic
func subscribeTopic(topic string, callback mqtt.MessageHandler) bool {
	token := client.Subscribe(topic, 1, callback)
	if token.WaitTimeout(10*time.Second) && token.Error() == nil {
		log.Printf("Subscribed to topic successed: %s", topic)
		return true
	} else {
		log.Printf("Subscribed to topic failed: %s, err: %v", topic, token.Error())
		return false
	}
}

// subscribeTopicOnce는 특정 주제를 한 번만 구독하고 메시지를 수신한 후 구독을 취소합니다.
// TODO : 필요없으면 삭제...?
// func subscribeTopicOnce(topic string, callback mqtt.MessageHandler) {
// 	go func() {
// 		token := client.Subscribe(topic, 1, func(client mqtt.Client, msg mqtt.Message) {
// 			// 메시지를 수신한 후 콜백을 호출합니다.
// 			callback(client, msg)

// 			// 구독을 취소합니다.
// 			if token := client.Unsubscribe(topic); token.Wait() && token.Error() != nil {
// 				log.Printf("Failed to unsubscribe from topic: %s, error: %v", topic, token.Error())
// 			} else {
// 				log.Printf("SubscribeOnce. Unsubscribe done topic : %s", topic)
// 			}
// 		})

// 		if token.Wait() && token.Error() != nil {
// 			log.Printf("Failed to subscribe to topic: %s, error: %v", topic, token.Error())
// 		} else {
// 			log.Printf("SubscribeOnce to topic: %s", topic)
// 		}
// 	}()
// }

func saveFileMap(fileName string, fileContent any) {
	filedata, err := json.Marshal(fileContent)
	if err == nil {
		saveFile(fileName, string(filedata))
	} else {
		log.Printf("saveFileMap error = %v", err)
	}
}

func saveFile(fileName, fileContent string) {
	// 파일 경로 설정
	fileName = strings.ReplaceAll(fileName, "/", "_")
	filePath := "ref_data/topic_json/" + fileName + ".json"

	// 파일 열기 (읽기-쓰기 모드로 열기, 파일이 없으면 생성)
	file, err := os.OpenFile(filePath, os.O_RDWR|os.O_CREATE|os.O_TRUNC, 0666)
	if err != nil {
		log.Printf("Failed to open file: %v", err)
		return
	}
	defer file.Close()

	// 파일 첫줄에 시간 입력
	nowTime := time.Now()
	file.WriteString("// " + nowTime.String() + "\n")

	// 파일에 문자열 쓰기
	_, err = file.WriteString(fileContent)
	if err != nil {
		log.Printf("Failed to write to file: %v", err)
		return
	}

	// 작성된 내용이 파일에 즉시 반영되도록 버퍼 비우기
	err = file.Sync()
	if err != nil {
		log.Printf("Failed to sync file: %v", err)
		return
	}

	// log.Println("Content has been successfully written to the file.(", filePath, ")")
}

// 파일에 string 이어서 저장.
func saveFileAppend(fileName, fileContent string) {
	// 파일 경로 설정
	fileName = strings.ReplaceAll(fileName, "/", "_")
	filePath := "ref_data/topic_json/" + fileName + ".json"

	// 파일 열기 (읽기-쓰기 모드로 열기, 파일이 없으면 생성)
	file, err := os.OpenFile(filePath, os.O_RDWR|os.O_CREATE|os.O_APPEND, 0666)
	if err != nil {
		log.Printf("Failed to open file: %v", err)
		return
	}
	defer file.Close()

	// 파일에 문자열 쓰기
	_, err = file.WriteString("\n[" + time.Now().String() + "] " + fileContent)
	if err != nil {
		log.Printf("Failed to write to file: %v", err)
		return
	}

	// 작성된 내용이 파일에 즉시 반영되도록 버퍼 비우기
	err = file.Sync()
	if err != nil {
		log.Printf("Failed to sync file: %v", err)
		return
	}
}
