package main

import (
	"fmt"
	"jibi/devicemanager/mqttclient"
	"os"
	"os/signal"
	"syscall"
)

func main() {
	// MQTT client
	broker := "tcp://localhost:1883"
	clientID := "jibiDeviceManager"
	client := mqttclient.GetMQTTClient(broker, clientID)

	// 프로그램이 종료되지 않도록 대기
	waitForExitSignal()

	// 연결 종료
	client.Disconnect(250)
	fmt.Println("Disconnected")
}

func waitForExitSignal() {
	c := make(chan os.Signal, 1)
	signal.Notify(c, os.Interrupt, syscall.SIGTERM)
	<-c
}
