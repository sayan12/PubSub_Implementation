/*
 * Video 5: Multithreaded Pub-Sub Implementation
 * 
 * EVOLUTION FROM VIDEO 4:
 * ======================
 * This version evolves from the thread-safe implementation in video 4.
 * 
 * KEY CHANGES:
 * 1. Added #include <thread> and <chrono>
 * 2. Modified main() - Now runs processMessages() in a separate thread
 * 3. Broker class stays the same (already thread-safe from video 4!)
 * 
 * HOW IT EVOLVES:
 * - Video 4 code is thread-safe but processes in same thread as publishing
 * - Here we create a dedicated thread for processing
 * - Main thread can publish while processing thread handles messages
 * - True concurrent execution - publishing and processing happen simultaneously
 * - Broker code from video 4 doesn't change - it's already ready for this!
 */

#include <iostream>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>
// EVOLUTION: Added thread support (video 4 already had mutex/condition_variable)
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>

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
    mutex mutex_;
    condition_variable cond_;
public:
    void subscribe(const string &topic, Subscriber *sub);
    void publish(const string &topic, Message *message);
    void processMessages();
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
// EVOLUTION: These methods are IDENTICAL to video 4!
// ==================================================
// The Broker class doesn't need to change - it's already thread-safe!
// We just use it differently in main() by running processMessages() in a thread.
void Broker::subscribe(const string &topic, Subscriber *sub) {
    lock_guard<mutex> lock(mutex_);
    subscribers[topic].push_back(sub);
}

void Broker::publish(const string &topic, Message *message) {
    {
        lock_guard<mutex> lock(mutex_);
        topics[topic].push(message);
    }
    cond_.notify_all();
}

void Broker::processMessages() {
    unique_lock<mutex> lock(mutex_);
    while (true) {
        cond_.wait(lock, [this]{
            for (const auto &topic : topics) {
                if (!topic.second.empty()) {
                    return true;
                }
            }
            return false;
        });
        for (auto &topic : topics) {
            string topic_name = topic.first;
            queue<Message*> &q = topic.second;
            while (!q.empty()) {
                Message *m = q.front();
                q.pop();
                vector<Subscriber*> &subs = subscribers[topic_name];
                for (auto &sub : subs) {
                    sub->receive(m, topic_name);
                }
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
    cout << "=== Multithreaded Pub-Sub Demo ===" << endl << endl;
    
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    // EVOLUTION FROM VIDEO 4:
    // =======================
    // In video 4, we called: broker.processMessages() directly (blocking)
    // Now we run it in a SEPARATE THREAD - this is the key evolution!
    cout << "Starting processing thread..." << endl;
    thread processingThread(&Broker::processMessages, &broker);
    // NEW: processMessages() now runs in background, main thread continues!

    // EVOLUTION: Main thread can now publish while processing happens in parallel
    cout << "Main thread: Publishing messages..." << endl;
    pub.publish("A", new Message("Hello, Topic A!"));
    pub.publish("A", new Message("Message 2"));
    pub.publish("A", new Message("Message 3"));
    cout << "Main thread: All messages published (non-blocking)!" << endl;
    // At this point, processingThread is already handling these messages!

    // Give processing thread time to work
    cout << "\nMain thread: Waiting for processing..." << endl;
    this_thread::sleep_for(chrono::seconds(2));
    // During this sleep, processingThread is actively processing messages!

    cout << "\nNote: In production, you'd add a stop flag to gracefully" << endl;
    cout << "shutdown the processing thread. For this demo, we'll let it run." << endl;
    
    // EVOLUTION SUMMARY:
    // Video 2: Synchronous (blocking)
    // Video 3: Asynchronous (decoupled, but single-threaded)
    // Video 4: Thread-safe (safe for multiple threads, but still single processing)
    // Video 5: Multithreaded (true concurrent execution!)
    
    return 0;
}

