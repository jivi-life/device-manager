package mqttclient

import (
	"encoding/json"
	"log"
	"strings"

	mqtt "github.com/eclipse/paho.mqtt.golang"
)

// jibimqtt.go
// desc : JIBI 내부용 MQTT 프로토콜을 다룸.

func startJibiMqtt() {
	// jibi ipc 관련
	go subscribeTopic("jibi/devicemanager/request/set/+", requestSetHandler)                  // Device Set 요청
	go subscribeTopic("jibi/devicemanager/request/permitjoin", requestPermitjoinHandler)      // 다른 프로세스로부터의 요청 처리
	go subscribeTopic("jibi/devicemanager/request/device/remove", requestDeviceRemoveHandler) // 디바이스 삭제 요청
}

func requestSetHandler(client mqtt.Client, msg mqtt.Message) {
	topic := msg.Topic()
	payload := msg.Payload()
	log.Printf("requestHandler. topic=%s, payload=%s", topic, payload)
	deviceName := strings.Split(topic, "/")[4]
	requestSetDevice(deviceName, payload)
}

func requestSetDevice(deviceName string, payload []byte) {
	var reqSetValue map[string]interface{}
	sendSetValue := make(map[string]interface{})
	if err := json.Unmarshal(payload, &reqSetValue); err == nil {
		//log.Printf("1. %s", reqSetValue)
		for stateName := range reqSetValue {
			stateExposeData := deviceExposeDoc[deviceName][stateName].(map[string]interface{})
			// log.Printf("2. %s, %d", stateExposeData, stateExposeData["access"].(int))
			if accessVal, ok := stateExposeData["access"].(int); ok {
				if (accessVal & 2) == 2 {
					// 두번째 비트가 1인 경우 (set 가능)
					switch stateExposeData["type"].(string) {
					//Type 확인 후 값 설정하여 request send
					case "binary":
						{
							// log.Printf("3. %v", reqSetValue[stateName].(bool))
							if reqSetValue[stateName].(bool) {
								sendSetValue[stateName] = stateExposeData["value_on"]
							} else {
								sendSetValue[stateName] = stateExposeData["value_off"]
							}
						}
					case "enum":
						{
							sendSetValue[stateName] = reqSetValue[stateName]
						}
					}

					publishMessage("zigbee2mqtt/"+deviceName+"/set", sendSetValue)
				} else {
					// set 불가능!
					log.Printf("CAN NOT SET. %s:%s", deviceName, stateName)
				}
			}
		}
	}
}

func requestPermitjoinHandler(client mqtt.Client, msg mqtt.Message) {
	topic := msg.Topic()
	payload := msg.Payload()
	log.Printf("requestPermitjoinHandler. topic=%s, payload=%s", topic, payload)
	StartPermitJoin()
}

// 디바이스 삭제 요청
// 입력 msg : {"id": ["device_id", "device_id", ...], "force": false, "block": false}
func requestDeviceRemoveHandler(client mqtt.Client, msg mqtt.Message) {
	type deviceRemoveRequest struct {
		Id    []string `json:"id"`
		Force bool     `json:"force"`
		Block bool     `json:"block"`
	}
	topic := msg.Topic()
	payload := msg.Payload()
	log.Printf("requestDeviceRemoveHandler. topic=%s, payload=%s", topic, payload)
	var reqRemoveDevice deviceRemoveRequest
	if err := json.Unmarshal(payload, &reqRemoveDevice); err == nil {
		for _, deviceId := range reqRemoveDevice.Id {
			RequestDeviceRemove(deviceId, reqRemoveDevice.Force, reqRemoveDevice.Block)
		}
	}
}

// 디바이스 삭제완료 publish
func publishDeviceRemoveComplete(deviceId string) {
	payload := make(map[string]interface{})
	payload["id"] = deviceId
	publishMessage("jibi/devicemanager/device/remove/complete", payload)
}
