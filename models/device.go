package models

type Device struct {
	Definition         Definition             `json:"definition"`
	Disabled           bool                   `json:"disabled"`
	Endpoints          map[string]interface{} `json:"endpoints"`
	FriendlyName       string                 `json:"friendly_name"`
	IEEEAddress        string                 `json:"ieee_address"`
	InterviewCompleted bool                   `json:"interview_completed"`
	Interviewing       bool                   `json:"interviewing"`
	Manufacturer       string                 `json:"manufacturer"`
	ModelID            string                 `json:"model_id"`
	NetworkAddress     int                    `json:"network_address"`
	PowerSource        string                 `json:"power_source"`
	SoftwareBuildID    string                 `json:"software_build_id"`
	Supported          bool                   `json:"supported"`
	DeviceType         DeviceType             `json:"type"`
}

type DeviceType string

const (
	Coordinator DeviceType = "Coordinator"
	Router      DeviceType = "Router"
	EndDevice   DeviceType = "EndDevice"
	Unknown     DeviceType = "Unknown"
	GreenPower  DeviceType = "GreenPower"
)

type Definition struct {
	Description string                   `json:"description"`
	Exposes     []map[string]interface{} `json:"exposes"`
	Model       string                   `json:"model"`
	Options     []map[string]interface{} `json:"options"`
	SupportsOTA bool                     `json:"supports_ota"`
	Vendor      string                   `json:"vendor"`
}

type Access int

const (
	//Bit 0: The property can be found in the published state of this device
	STATE Access = 0b001
	//Bit 1: The property can be set with a /set command
	SET Access = 0b010
	//Bit 2: The property can be retrieved with a /get command
	GET Access = 0b100
	//Bitwise inclusive OR of STATE and SET : 0b001 | 0b010
	STATE_SET Access = STATE | SET
	//Bitwise inclusive OR of STATE and GET : 0b001 | 0b100
	STATE_GET Access = STATE | GET
	//Bitwise inclusive OR of STATE and GET and SET : 0b001 | 0b100 | 0b010
	ALL Access = STATE | SET | GET
)

type ExposeType string

const (
	Switch    ExposeType = "switch"
	Lock      ExposeType = "lock"
	Binary    ExposeType = "binary"
	List      ExposeType = "list"
	Numeric   ExposeType = "numeric"
	Enum      ExposeType = "enum"
	Text      ExposeType = "text"
	Composite ExposeType = "composite"
	Light     ExposeType = "light"
	Cover     ExposeType = "cover"
	Fan       ExposeType = "fan"
	Climate   ExposeType = "climate"
)
