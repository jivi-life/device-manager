package mqttclient

import (
	"encoding/json"
	"jibi/devicemanager/models"
	"jibi/devicemanager/utils"
	"log"
	"time"

	mqtt "github.com/eclipse/paho.mqtt.golang"
)

var (
	devices             []models.Device                           // 전체 디바이스 정보(raw data)
	deviceStateDoc      = make(map[string]interface{})            // 디바이스 state 정보
	deviceExposeDoc     = make(map[string]map[string]interface{}) // 디바이스 expose 정보
	subscribeDeviceList = make(map[string]bool)                   // state 구독중인 device
	permitJoinTimer     = utils.NewTimer(0, permitJoinTimerAction)
)

func startZigbee2mqtt() {
	// zigbee2mqtt 관련
	go subscribeTopic("zigbee2mqtt/bridge/devices", deviceListHandler)                   // device list
	go subscribeTopic("zigbee2mqtt/bridge/response/permit_join", responsePermitJoin)     // 디바이스 join 허용 응답 구독
	go subscribeTopic("zigbee2mqtt/bridge/response/device/remove", responseDeviceRemove) // 디바이스 삭제 응답 구독
	go subscribeTopic("zigbee2mqtt/#", nil)                                              // FOR TEST
	go subscribeTopic("zigbee2mqtt/bridge/logging", logging)                             // FOR TEST
}

func deviceListHandler(client mqtt.Client, msg mqtt.Message) {
	// FOR TEST
	saveFile(msg.Topic(), string(msg.Payload()))
	// log.Print("deviceListHandler")
	err := json.Unmarshal(msg.Payload(), &devices)
	if err != nil {
		log.Printf("[deviceListHandler] Failed to unmarshal device data. %v", err)
	}
	for _, device := range devices {
		if device.DeviceType != "Coordinator" { //Coordinator가 아니면
			// log.Printf("fname = %s is not Coordinator", device.FriendlyName)
			// expose 정보가 있는 디바이스만 처리.
			if device.Definition.Exposes != nil {
				// 디바이스 expose 저장.
				if _, exists := deviceExposeDoc[device.FriendlyName]; !exists {
					// log.Printf("fname = %s is not exists in deviceExposeDoc", device.FriendlyName)
					deviceExposeDoc[device.FriendlyName] = make(map[string]interface{})
					for _, expose := range device.Definition.Exposes {
						// log.Printf("for loop. expose = %v", expose)
						filterExposeData(deviceExposeDoc[device.FriendlyName], expose)
					}

					// expose 데이터 발행.
					publishMessageRetained("jibi/devicemanager/deviceExposeDoc", deviceExposeDoc)
					// FOR TEST expose data 확인용
					saveFileMap("exposedata_origin_"+device.FriendlyName, device.Definition.Exposes)
					saveFileMap("exposedata_filter_"+device.FriendlyName, deviceExposeDoc[device.FriendlyName])
				}
			}

			//디바이스 상태 구독.
			if val, exists := subscribeDeviceList[device.FriendlyName]; !exists || !val {
				subscribeDeviceList[device.FriendlyName] = false
				topic := "zigbee2mqtt/" + device.FriendlyName
				go func() {
					if subscribeTopic(topic, deviceMessageHandler) {
						subscribeDeviceList[device.FriendlyName] = true
						// state 요청
						// publishMessage(topic+"/get", "{\"state\":\"\"}") // 이거 안됨. '\' 를 인식함
						_reqStateJson := make(map[string]interface{})
						_reqStateJson["state"] = ""
						publishMessage(topic+"/get", _reqStateJson)
					} else {
						delete(subscribeDeviceList, device.FriendlyName)
					}
				}()
			}
		}
	}

	// FOR TEST : deviceExposeDoc 저장.(확인용)
	saveFileMap("deviceExposeDoc", deviceExposeDoc)
}

// expose 정보를 재구성.
//
// topic_json_ex/deviceExposeDoc.json 파일 참고
//
//	"디바이스 이름" - "property" - "property 정보 들"
func filterExposeData(data, expose map[string]interface{}) {
	if accessFloatVal, exists := expose["access"]; exists {
		childRtn := make(map[string]interface{})
		childRtn["access"] = int(accessFloatVal.(float64))
		childRtn["type"] = expose["type"]

		switch childRtn["type"] {
		// exists check 하는 값은 optional이고 안하는건 필수라서 안함.
		case "binary":
			childRtn["value_on"] = expose["value_on"]
			childRtn["value_off"] = expose["value_off"]
			if val, exists := expose["value_toggle"]; exists {
				childRtn["value_toggle"] = val
			}
		case "numeric":
			if val, exists := expose["value_max"]; exists {
				childRtn["value_max"] = val
			}
			if val, exists := expose["value_min"]; exists {
				childRtn["value_min"] = val
			}
			if val, exists := expose["value_step"]; exists {
				childRtn["value_step"] = val
			}
			if val, exists := expose["unit"]; exists {
				childRtn["unit"] = val
			}
		case "enum":
			childRtn["values"] = expose["values"]
		case "text": // text는 할게없는디
		case "composite":
			// features 꺼내서 돌려
			for _, feature := range expose["features"].([]map[string]interface{}) {
				filterExposeData(data, feature)
			}
		case "list":
			// item_type 꺼내서 돌려
			filterExposeData(data, expose["item_type"].(map[string]interface{}))
		}

		data[expose["property"].(string)] = childRtn
	} else {
		// access 없으면 features 꺼내서 돌림.
		for _, feature := range expose["features"].([]interface{}) {
			filterExposeData(data, feature.(map[string]interface{}))
		}
	}
}

func logging(client mqtt.Client, msg mqtt.Message) {
	// log.Printf("Logging. payload = %s", string(msg.Payload()))
	saveFileAppend(msg.Topic(), string(msg.Payload()))
}

// Device 상태 저장 및 발행.
func deviceMessageHandler(client mqtt.Client, msg mqtt.Message) {
	deviceId := msg.Topic()[12:] // 앞부분의 "zigbee2mqtt/" 자르기.
	state := make(map[string]interface{})
	err := json.Unmarshal(msg.Payload(), &state)
	if err != nil {
		log.Printf("[deviceMessageHandler] Failed to unmarshal JSON. topic = %s, data: %v", deviceId, err)
		return
	}

	// deviceExposeDoc에 expose 데이터가 있는 state 값만 저장.
	// TODO : expose에 없고 state에는 값을 주는 경우가 있음... = expose 데이터가 쓰레기인 경우가 있음.
	for key := range state {
		if _, exists := deviceExposeDoc[deviceId][key]; !exists {
			delete(state, key)
		}
	}

	deviceStateDoc[deviceId] = state

	// Device state 정보 jibi 내 발행.
	// TODO : topic에 deviceId 와 같이 topic 정보가 동적으로 변하는 케이스를 줄이는게 좋을듯...
	// TODO : retained로 할지 말지는 추후 결정.
	// publishMessageRetained("jibi/devicemanager/devicestate/"+deviceId, state)
	publishMessage("jibi/devicemanager/devicestate/"+deviceId, state)

	// FOR TEST
	saveFileMap(deviceId+"_state", state)
}

// FOR TEST 구독하지 않은 주제의 기본 메시지 핸들러 (테스트 용)
func receivedDefaultMessage(client mqtt.Client, msg mqtt.Message) {
	// log.Print("receivedDefaultMessage")
	// 장치 메시지 처리 로직
	topic := msg.Topic()
	payload := string(msg.Payload())

	// payload := string(msg.Payload())
	// 메시지 처리 로직 구현 (예: 장치 등록, 상태 업데이트 등)
	log.Println("No Processing message topic: ", topic)

	// FOR TEST:모든 topic 파일로 저장.
	saveFile(topic, payload)
}

// 새로운 Device 등록 Start (permit_join)
func StartPermitJoin() {
	topic := "zigbee2mqtt/bridge/request/permit_join"

	payload := make(map[string]interface{})
	payload["value"] = true
	payload["time"] = 20 // 20초 동안 permit join 활성화
	// payload["transaction"] = "tmpjibi##@@" // "transaction": "tmpjibi##@@" 같이 transaction id를 넣어서 주고 받을 수도 있음.

	publishMessage(topic, payload)
}

// Device 등록 Stop (permit_join)
func StopPermitJoin() {
	topic := "zigbee2mqtt/bridge/request/permit_join"
	payload := make(map[string]interface{})
	payload["value"] = false
	publishMessage(topic, payload)
}

// TODO : 새로운 Device 등록 기능의 callback.
// Device 등록(permit_join) 요청의 응답 처리.
func responsePermitJoin(client mqtt.Client, msg mqtt.Message) {
	// log.Print("responsePermitJoin")
	// JSON 형식으로 변환할 구조체 정의
	type st_innerData struct {
		Time  int  `json:"time"`
		Value bool `json:"value"`
	}
	type st_payload struct {
		Data        st_innerData `json:"data"`
		Status      string       `json:"status"`
		Transaction string       `json:"transaction,omitempty"`
	}

	// 바이트 슬라이스를 JSON으로 변환
	var payload st_payload
	err := json.Unmarshal(msg.Payload(), &payload)
	if err != nil {
		log.Printf("Failed to unmarshal JSON: %v", err)
	} else {
		if payload.Status == "ok" {
			if payload.Data.Value {
				// 연결 허용 Start, timer 시작
				log.Printf("Start permit join in %d sec.", payload.Data.Time)

				if !permitJoinTimer.IsRunning() {
					log.Printf("timer is not runing...")
					permitJoinTimer.Start(payload.Data.Time)
				} else {
					log.Printf("timer is runing...")
				}
			} else {
				// 연결 허용 STOP
				if permitJoinTimer.IsRunning() {
					permitJoinTimer.Stop()
				}
			}
		}
	}
}

// zigbee device 연결 허용 중, 연결 허용 timer 남은 시간 발행.
func permitJoinTimerAction(remainTime time.Duration) {
	payload := make(map[string]interface{})
	payload["time"] = int(remainTime.Seconds())
	publishMessage("jibi/devicemanager/permitjointimer", payload)
	if int(remainTime.Seconds()) == 0 {
		StopPermitJoin()
	}
}

// 디바이스 삭제.
func RequestDeviceRemove(deviceId string, force bool, block bool) {
	payload := make(map[string]interface{})
	payload["id"] = deviceId
	payload["force"] = true

	if block {
		payload["block"] = true
	}
	publishMessage("zigbee2mqtt/bridge/request/device/remove", payload)
}

func responseDeviceRemove(client mqtt.Client, msg mqtt.Message) {
	log.Printf("responseDeviceRemove. payload = %s", string(msg.Payload()))
	//ex data ok) payload = {"data":{"block":false,"force":false,"id":"0x70b3d52b6005b65d"},"status":"ok","transaction":"7jvy5-22"}
	//ex data err) payload = {"data":{},"error":"Failed to remove device '0x70b3d52b6005b65d' (block: false, force: false) (Error: AREQ - ZDO - mgmtLeaveRsp after 10000ms)","status":"error"}
	_payload := make(map[string]interface{})
	err := json.Unmarshal(msg.Payload(), &_payload)
	if err != nil {
		log.Printf("Failed to unmarshal JSON: %v", err)
	} else {
		if _payload["status"] == "ok" {
			deviceId := _payload["data"].(map[string]interface{})["id"].(string)
			RemoveDeviceData(deviceId)
		} else {
			log.Printf("Failed to remove device")
			// force가 false이면 force로 재시도.
			// if !_payload["data"].(map[string]interface{})["force"].(bool) {
			// 	log.Printf("Retrying device removal with force. id = %s", _payload["data"].(map[string]interface{})["id"])
			// 	RequestDeviceRemove(deviceId, true, false)
			// }
		}
	}
}

// Device data 삭제.
func RemoveDeviceData(deviceId string) {
	delete(deviceStateDoc, deviceId)
	delete(deviceExposeDoc, deviceId)
	delete(subscribeDeviceList, deviceId)
	log.Printf("Remove device data. id = %s", deviceId)
	// expose 데이터 발행.
	publishMessageRetained("jibi/devicemanager/deviceExposeDoc", deviceExposeDoc)
	publishDeviceRemoveComplete(deviceId)
}

// TODO : /opt/zigbee2mqtt/data 에 있는 데이터로 최초 Device 정보와 상태 setting. 필요 할 까...???(검토 필요...)
