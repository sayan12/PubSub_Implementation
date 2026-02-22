/*
 * Video 2: Synchronous Pub-Sub Implementation
 * 
 * FOUNDATION CODE - This is the base implementation that all subsequent
 * videos will evolve from. Keep this code simple and clear!
 * 
 * This is a basic synchronous pub-sub system where publishers
 * wait for all subscribers to process messages before continuing.
 * 
 * EVOLUTION PATH:
 * - Video 3: Will modify publish() to be non-blocking and add processMessages()
 * - Video 4: Will add mutex/condition_variable for thread safety
 * - Video 5: Will run processMessages() in a separate thread
 */

#include <bits/stdc++.h>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>

using namespace std;

// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================

class Subscriber;

// ============================================================================
// CLASS DECLARATIONS
// ============================================================================

class Message {
    string message;
public:
    Message(string message);
    string getMessage() const;
};

class Broker {
    unordered_map<string, queue<Message*>> topics;
    unordered_map<string, vector<Subscriber*>> subscribers;
public:
    void subscribe(const string &topic, Subscriber *sub);
    void publish(const string &topic, Message *message);
};

class Publisher {
    Broker *broker;
public:
    Publisher(Broker &broker);
    void publish(const string &topic, Message *message);
};

class Subscriber {
    Broker *broker;
public:
    Subscriber(Broker &broker);
    void subscribe(const string &topic);
    void receive(const Message *message, const string &topic);
};

// ============================================================================
// METHOD DEFINITIONS
// ============================================================================

// Message class methods
Message::Message(string message) : message(message) {}

string Message::getMessage() const {
    return message;
}

// Broker class methods
void Broker::subscribe(const string &topic, Subscriber *sub) {
    subscribers[topic].push_back(sub);
}

void Broker::publish(const string &topic, Message *message) {
    topics[topic].push(message);
    // Synchronous: notify all subscribers immediately and wait
    for (auto &sub : subscribers[topic]) {
        sub->receive(message, topic);
    }
}

// Publisher class methods
Publisher::Publisher(Broker &broker) : broker(&broker) {}

void Publisher::publish(const string &topic, Message *message) {
    broker->publish(topic, message);
}

// Subscriber class methods
Subscriber::Subscriber(Broker &broker) : broker(&broker) {}

void Subscriber::subscribe(const string &topic) {
    broker->subscribe(topic, this);
}

void Subscriber::receive(const Message *message, const string &topic) {
    cout << "Received message: " << message->getMessage() 
         << ", from topic: " << topic << endl;
}

int main() {
    cout << "=== Synchronous Pub-Sub Demo ===" << endl << endl;
    
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    cout << "Publishing message to topic 'A'..." << endl;
    pub.publish("A", new Message("Hello, Topic A!"));
    
    cout << "\nNote: Publisher waited for both subscribers to process." << endl;
    cout << "This is synchronous behavior - blocking until all subscribers finish." << endl;
    
    return 0;
}
