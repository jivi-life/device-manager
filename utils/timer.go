package utils

import (
	"sync"
	"time"
)

// Timer struct
type Timer struct {
	duration time.Duration
	ticker   *time.Ticker
	stop     chan bool
	running  bool
	mu       sync.Mutex
	action   func(remaining time.Duration)
}

// NewTimer initializes a new Timer with a custom action
func NewTimer(seconds int, action func(remaining time.Duration)) *Timer {
	return &Timer{
		duration: time.Duration(seconds) * time.Second,
		stop:     make(chan bool),
		action:   action,
	}
}

// Start begins the timer
func (t *Timer) Start(seconds ...int) {
	t.mu.Lock()
	if t.running {
		t.mu.Unlock()
		return
	}
	t.running = true
	if t.ticker == nil {
		t.ticker = time.NewTicker(1 * time.Second)
	} else {
		t.ticker.Reset(1 * time.Second)
	}
	if len(seconds) > 0 {
		t.duration = time.Duration(seconds[0]) * time.Second
	}
	t.mu.Unlock()

	go func() {
		for {
			select {
			case <-t.ticker.C:
				t.mu.Lock()
				t.duration -= 1 * time.Second
				t.action(t.duration)
				if t.duration <= 0 {
					t.mu.Unlock()
					t.Stop()
					return
				}
				t.mu.Unlock()
			case <-t.stop:
				t.ticker.Stop()
				t.mu.Lock()
				t.running = false
				t.mu.Unlock()
				return
			}
		}
	}()
}

// Stop halts the timer
func (t *Timer) Stop() {
	t.mu.Lock()
	defer t.mu.Unlock()
	if t.running {
		close(t.stop)
		t.stop = make(chan bool)
		t.running = false
		t.action(0)
	}
}

// IsRunning returns true if the timer is currently running
func (t *Timer) IsRunning() bool {
	t.mu.Lock()
	defer t.mu.Unlock()
	return t.running
}
