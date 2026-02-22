/*
 * Video 4: Thread-Safe Pub-Sub with Mutex
 * 
 * EVOLUTION FROM VIDEO 3:
 * ======================
 * This version evolves from the asynchronous implementation in video 3.
 * 
 * KEY CHANGES:
 * 1. Added #include <mutex> and <condition_variable>
 * 2. Added mutex_ and cond_ members to Broker class
 * 3. Wrapped all shared data access with mutex locks
 * 4. Added condition variable for efficient waiting
 * 
 * HOW IT EVOLVES:
 * - Video 3 code works, but NOT thread-safe (race conditions possible)
 * - Here we add mutex protection to prevent data corruption
 * - lock_guard for simple locking (subscribe, publish)
 * - unique_lock for condition variable (processMessages)
 * - Same functionality as video 3, but now safe for multiple threads
 */

#include <iostream>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>
// EVOLUTION: Added these headers for thread safety
#include <mutex>
#include <condition_variable>
#include <thread>   // NEW: Needed to run broker in separate thread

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
    // EVOLUTION: Added these members - didn't exist in video 3!
    mutex mutex_;  // Protects shared data (topics, subscribers)
    condition_variable cond_;  // For efficient waiting in processMessages()

    // NEW: Graceful shutdown flag (required in real systems)
    bool stop = false;

public:
    void subscribe(const string &topic, Subscriber *sub);
    void publish(const string &topic, Message *message);
    void processMessages();
    void shutdown(); // NEW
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
// EVOLUTION FROM VIDEO 3:
// =======================
// In video 3, this was just: subscribers[topic].push_back(sub);
// Now we wrap it with a mutex lock to make it thread-safe.
// lock_guard automatically locks when created, unlocks when destroyed (RAII).
void Broker::subscribe(const string &topic, Subscriber *sub) {
    lock_guard<mutex> lock(mutex_);  // NEW: Lock before accessing shared data
    subscribers[topic].push_back(sub);
    // Lock automatically released here when lock_guard goes out of scope
}

// EVOLUTION FROM VIDEO 3:
// =======================
// In video 3, this was just: topics[topic].push(message);
// Now we:
//   1. Lock mutex before pushing (protects shared queue)
//   2. Unlock immediately after (short lock duration)
//   3. Notify waiting threads (wakes up processMessages() if it's waiting)
void Broker::publish(const string &topic, Message *message) 
{
    {
        lock_guard<mutex> lock(mutex_);  // NEW: Lock before accessing queue
        topics[topic].push(message);
        // Lock released here (lock_guard destroyed)
    }
    cond_.notify_one();  // NEW: Wake up any threads waiting in processMessages()
}

// EVOLUTION FROM VIDEO 3:
// =======================
// In video 3, this method had no locking - unsafe for multiple threads!
// Now we:
//   1. Use unique_lock (more flexible than lock_guard - needed for condition variable)
//   2. Wait efficiently using condition variable (instead of busy-waiting)
//   3. Lock protects all queue/subscriber access
//   4. Same processing logic as video 3, but now thread-safe
void Broker::processMessages() {
    unique_lock<mutex> lock(mutex_);  // NEW: Lock to protect shared data

    while (!stop) { // NEW: Allow graceful shutdown
        // EVOLUTION: NEW - Efficient waiting instead of busy-waiting
        // cond_.wait() unlocks mutex, waits for notification, then re-locks
        cond_.wait(lock, [this]{  // NEW: Wait until messages available
            if (stop) return true;
            for (const auto &topic : topics) {
                if (!topic.second.empty()) {
                    return true;
                }
            }
            return false;
        });
        
        // EVOLUTION: Same processing logic as video 3, but now protected by mutex
        for (auto &topic : topics) {
            string topic_name = topic.first;
            queue<Message*> &q = topic.second;

            while (!q.empty()) {
                Message *m = q.front();
                q.pop();

                // NEW SYSTEMS NOTE:
                // Copy subscribers and unlock before calling user code
                // Prevents DEADLOCK if subscriber calls broker again
                auto subs = subscribers[topic_name];
                lock.unlock();

                for (auto &sub : subs) {
                    sub->receive(m, topic_name);
                }

                delete m; // NEW: Prevent memory leak

                lock.lock();
            }
        }
    }
}

// NEW: Graceful shutdown method
void Broker::shutdown() {
    {
        lock_guard<mutex> lock(mutex_);
        stop = true;
    }
    cond_.notify_all();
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

// ============================================================================
// MAIN
// ============================================================================

int main() {
    cout << "=== Thread-Safe Pub-Sub Demo ===" << endl << endl;
    
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    cout << "Publishing message to topic 'A'..." << endl;
    pub.publish("A", new Message("Hello, Topic A!"));
    pub.publish("A", new Message("Second message"));

    cout << "\nProcessing messages (thread-safe)..." << endl;

    // IMPORTANT: processMessages must run in its own thread
    thread brokerThread([&broker]() {
        broker.processMessages();
    });

    this_thread::sleep_for(chrono::seconds(1));

    // Graceful shutdown (real systems requirement)
    broker.shutdown();
    brokerThread.join();

    return 0;
}
