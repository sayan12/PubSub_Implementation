/*
 * Video 3: Asynchronous Pub-Sub Implementation
 * 
 * EVOLUTION FROM VIDEO 2:
 * =======================
 * This version evolves from the synchronous implementation in video 2.
 * 
 * KEY CHANGES:
 * 1. Modified Broker::publish() - Removed immediate subscriber notification
 * 2. Added Broker::processMessages() - New method to process queued messages
 * 3. Changed main() - Now calls processMessages() separately
 * 
 * HOW IT EVOLVES:
 * - In video 2, publish() immediately notified subscribers (blocking)
 * - Here, publish() just queues messages (non-blocking)
 * - New processMessages() handles subscriber notification separately
 * - This decouples publishing from processing
 */

#include <iostream>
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
    // EVOLUTION: Added new method to process messages separately
    void processMessages();  // NEW: Process queued messages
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

// EVOLUTION FROM VIDEO 2:
// =======================
// In video 2, this method did:
//   1. topics[topic].push(message);
//   2. for (auto &sub : subscribers[topic]) { sub->receive(...); }
//
// Now we REMOVED step 2 - we only queue the message!
// This makes publish() non-blocking - it returns immediately.
void Broker::publish(const string &topic, Message *message) {
    topics[topic].push(message);
    // REMOVED: The for-loop that immediately notified subscribers
    // This is what makes it asynchronous!
}

// EVOLUTION: This is a BRAND NEW method - didn't exist in video 2!
// ================================================================
// This method contains the logic that was REMOVED from publish().
// Now we can call this separately, whenever we want to process messages.
// This decouples publishing (fast, non-blocking) from processing (can be slow).
void Broker::processMessages() {
    for (auto &topic : topics) {
        string topic_name = topic.first;
        queue<Message*> &q = topic.second;
        while (!q.empty()) {
            Message *m = q.front();
            q.pop();
            vector<Subscriber*> &subs = subscribers[topic_name];
            // This is the subscriber notification logic that was in publish() in video 2
            for (auto &sub : subs) {
                sub->receive(m, topic_name);
            }
        }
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
    cout << "=== Asynchronous Pub-Sub Demo ===" << endl << endl;
    
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    cout << "Publishing message to topic 'A'..." << endl;
    pub.publish("A", new Message("Hello, Topic A!"));
    // EVOLUTION: In video 2, subscribers were notified here automatically.
    // Now publish() returns immediately - no waiting!
    cout << "Publish returned immediately (non-blocking)!" << endl;
    
    cout << "\nDoing other work..." << endl;
    // EVOLUTION: We can do other work here because publish() doesn't block!
    
    // EVOLUTION: NEW - We explicitly call processMessages() when ready
    cout << "\nNow processing messages..." << endl;
    broker.processMessages();  // This is where subscribers actually get notified
    
    cout << "\nNote: Publishing and processing are now decoupled!" << endl;
    cout << "Publisher doesn't wait for subscribers to process." << endl;
    
    return 0;
}

