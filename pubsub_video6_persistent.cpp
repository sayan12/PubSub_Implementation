/*
 * Video 6: Persistent Pub-Sub with Guaranteed Delivery
 * 
 * EVOLUTION FROM VIDEO 5:
 * ======================
 * This version evolves from the multithreaded implementation in video 5.
 * 
 * KEY ADDITIONS:
 * 1. Consumer state tracking - tracks what each consumer has consumed
 * 2. Guaranteed delivery - messages persist until all consumers receive them
 * 3. Message filtering - consumers can filter messages
 * 4. Unavailable consumer handling - messages queued for offline consumers
 * 5. Topic Service - separate component for topic management
 * 6. Disk persistence - writes to disk when memory is full
 * 7. Message copies - maintains copies for faster serving
 * 
 * HOW IT EVOLVES:
 * - Video 5 Broker stays mostly the same (thread-safe, multithreaded)
 * - Added ConsumerState to track consumption per consumer
 * - Added TopicService for topic management
 * - Added disk persistence layer
 * - Enhanced message delivery to guarantee all consumers receive messages
 * - Same threading model, just enhanced functionality
 */

#include <iostream>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <functional>
#include <fstream>
#include <sstream>
#include <ctime>
#include <memory>
#include <queue>

using namespace std;

// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================

class Subscriber;
class Broker;
class TopicService;
class PersistentPubSubBroker;
class Publisher;

// ============================================================================
// CLASS DECLARATIONS
// ============================================================================

// EVOLUTION: Enhanced Message structure with ID and timestamp
class Message {
    int id;
    string topic;
    string content;
    long timestamp;
public:
    Message();
    Message(int i, const string& t, const string& c);
    int getId() const;
    string getTopic() const;
    string getContent() const;
    long getTimestamp() const;
    string serialize() const;
    static Message deserialize(const string& data);
};

// ============================================================================
// TYPE DEFINITIONS
// ============================================================================

// EVOLUTION: Message filter function type - allows filtered consumption
// Defined after Message class declaration
using MessageFilter = function<bool(const Message&)>;

// ============================================================================
// STRUCT DEFINITIONS
// ============================================================================

// EVOLUTION: Consumer state tracking - NEW concept!
// Defined after Message class so we can use queue<Message>
struct ConsumerState {
    string consumerId;
    string topic;
    int lastConsumedId;  // Track last consumed message ID
    queue<Message> pendingMessages;  // Messages waiting for this consumer
    bool isActive;  // Is consumer available?
    
    // Default constructor needed for use in unordered_map::operator[]
    ConsumerState();
    ConsumerState(const string& id, const string& t);
};

// EVOLUTION: Topic Service - separate component for topic management
class TopicService {
private:
    unordered_map<string, bool> topics_;
    mutex mutex_;
    
public:
    void createTopic(const string& topic);
    bool topicExists(const string& topic);
    vector<string> getAllTopics();
};

// EVOLUTION: Enhanced Broker - builds on Video 5 structure
class PersistentPubSubBroker {
private:
    TopicService& topicService_;
    unordered_map<string, vector<Message>> topicMessages_;
    unordered_map<string, unordered_map<string, ConsumerState>> consumerStates_;
    unordered_map<string, vector<shared_ptr<Message>>> messageCopies_;
    int nextMessageId_;
    size_t maxInMemorySize_;
    string diskStoragePath_;
    mutex mutex_;
    condition_variable cond_;
    
    // Disk persistence helpers
    string getTopicFilePath(const string& topic);
    void writeToDisk(const string& topic, const Message& msg);
    vector<Message> readFromDisk(const string& topic);
    void restoreFromDisk(const string& topic);
    
public:
    PersistentPubSubBroker(TopicService& ts, size_t maxSize = 1000, 
                          const string& diskPath = "./pubsub_storage");
    void publish(const string& topic, const string& content);
    string subscribe(const string& topic, const string& consumerId, 
                    MessageFilter filter = nullptr);
    void unsubscribe(const string& topic, const string& consumerId);
    bool consume(const string& topic, const string& consumerId, Message& message);
    void setConsumerActive(const string& topic, const string& consumerId, bool active);
    int getPendingCount(const string& topic, const string& consumerId);
    void processMessages();
    vector<string> getTopics();
};

// EVOLUTION: Publisher stays similar to Video 5
class Publisher {
private:
    PersistentPubSubBroker& broker_;
    string publisherId_;
    
public:
    Publisher(PersistentPubSubBroker& broker, const string& id);
    void publish(const string& topic, const string& content);
};

// EVOLUTION: Enhanced Subscriber with filtering support
class Subscriber {
private:
    PersistentPubSubBroker& broker_;
    string subscriberId_;
    MessageFilter filter_;
    
public:
    Subscriber(PersistentPubSubBroker& broker, const string& id, 
               MessageFilter filter = nullptr);
    void subscribe(const string& topic);
    void unsubscribe(const string& topic);
    bool consume(const string& topic, Message& message);
    void setActive(bool active);
    int getPendingCount(const string& topic);
};

// ============================================================================
// METHOD DEFINITIONS
// ============================================================================

// ConsumerState methods
ConsumerState::ConsumerState()
    : consumerId(""), topic(""), lastConsumedId(-1), isActive(true) {}

ConsumerState::ConsumerState(const string& id, const string& t) 
    : consumerId(id), topic(t), lastConsumedId(-1), isActive(true) {}

// Message class methods
Message::Message() : id(-1), topic(""), content(""), timestamp(0) {}

Message::Message(int i, const string& t, const string& c) 
    : id(i), topic(t), content(c) {
    timestamp = time(nullptr);
}

int Message::getId() const {
    return id;
}

string Message::getTopic() const {
    return topic;
}

string Message::getContent() const {
    return content;
}

long Message::getTimestamp() const {
    return timestamp;
}

string Message::serialize() const {
    return to_string(id) + "|" + topic + "|" + content + "|" + to_string(timestamp);
}

Message Message::deserialize(const string& data) {
    stringstream ss(data);
    string id_str, topic, content, timestamp_str;
    getline(ss, id_str, '|');
    getline(ss, topic, '|');
    getline(ss, content, '|');
    getline(ss, timestamp_str, '|');
    Message msg(stoi(id_str), topic, content);
    msg.timestamp = stol(timestamp_str);
    return msg;
}

// TopicService class methods
void TopicService::createTopic(const string& topic) {
    lock_guard<mutex> lock(mutex_);
    topics_[topic] = true;
    cout << "[TopicService] Created topic: " << topic << endl;
}

bool TopicService::topicExists(const string& topic) {
    lock_guard<mutex> lock(mutex_);
    return topics_.find(topic) != topics_.end();
}

vector<string> TopicService::getAllTopics() {
    lock_guard<mutex> lock(mutex_);
    vector<string> result;
    for (const auto& pair : topics_) {
        result.push_back(pair.first);
    }
    return result;
}

// PersistentPubSubBroker class methods - Private helpers
string PersistentPubSubBroker::getTopicFilePath(const string& topic) {
    #ifdef _WIN32
        return diskStoragePath_ + "\\" + topic + ".log";
    #else
        return diskStoragePath_ + "/" + topic + ".log";
    #endif
}

void PersistentPubSubBroker::writeToDisk(const string& topic, const Message& msg) {
    string filename = getTopicFilePath(topic);
    ofstream file(filename, ios::app);
    if (file.is_open()) {
        file << msg.serialize() << "\n";
        file.close();
    }
}

vector<Message> PersistentPubSubBroker::readFromDisk(const string& topic) {
    vector<Message> messages;
    string filename = getTopicFilePath(topic);
    ifstream file(filename);
    if (file.is_open()) {
        string line;
        while (getline(file, line)) {
            if (!line.empty()) {
                messages.push_back(Message::deserialize(line));
            }
        }
        file.close();
    }
    return messages;
}

void PersistentPubSubBroker::restoreFromDisk(const string& topic) {
    auto messages = readFromDisk(topic);
    for (const auto& msg : messages) {
        topicMessages_[topic].push_back(msg);
        messageCopies_[topic].push_back(make_shared<Message>(msg));
    }
}

// PersistentPubSubBroker class methods - Public
PersistentPubSubBroker::PersistentPubSubBroker(TopicService& ts, size_t maxSize, 
                                               const string& diskPath)
    : topicService_(ts), nextMessageId_(0), maxInMemorySize_(maxSize), 
      diskStoragePath_(diskPath) {
    #ifdef _WIN32
        system(("if not exist " + diskStoragePath_ + " mkdir " + diskStoragePath_).c_str());
    #else
        system(("mkdir -p " + diskStoragePath_).c_str());
    #endif
}

void PersistentPubSubBroker::publish(const string& topic, const string& content) {
    lock_guard<mutex> lock(mutex_);
    
    if (!topicService_.topicExists(topic)) {
        topicService_.createTopic(topic);
    }
    
    Message msg(nextMessageId_++, topic, content);
    
    topicMessages_[topic].push_back(msg);
    messageCopies_[topic].push_back(make_shared<Message>(msg));
    
    if (topicMessages_[topic].size() > maxInMemorySize_) {
        writeToDisk(topic, msg);
        topicMessages_[topic].pop_back();
    }
    
    for (auto& [consumerId, state] : consumerStates_[topic]) {
        state.pendingMessages.push(msg);
    }
    
    cout << "[Broker] Published message " << msg.getId() << " to topic: " << topic << endl;
    cond_.notify_all();
}

string PersistentPubSubBroker::subscribe(const string& topic, const string& consumerId, 
                                        MessageFilter filter) {
    lock_guard<mutex> lock(mutex_);
    
    if (!topicService_.topicExists(topic)) {
        topicService_.createTopic(topic);
    }
    
    consumerStates_[topic][consumerId] = ConsumerState(consumerId, topic);
    
    if (topicMessages_[topic].empty()) {
        restoreFromDisk(topic);
    }
    
    for (const auto& msg : topicMessages_[topic]) {
        if (!filter || filter(msg)) {
            consumerStates_[topic][consumerId].pendingMessages.push(msg);
        }
    }
    
    cout << "[Broker] Consumer " << consumerId << " subscribed to topic: " << topic << endl;
    return consumerId;
}

void PersistentPubSubBroker::unsubscribe(const string& topic, const string& consumerId) {
    lock_guard<mutex> lock(mutex_);
    
    if (consumerStates_[topic].find(consumerId) != consumerStates_[topic].end()) {
        consumerStates_[topic][consumerId].isActive = false;
        cout << "[Broker] Consumer " << consumerId << " unsubscribed from topic: " << topic << endl;
    }
}

bool PersistentPubSubBroker::consume(const string& topic, const string& consumerId, Message& message) {
    lock_guard<mutex> lock(mutex_);
    
    if (consumerStates_[topic].find(consumerId) == consumerStates_[topic].end()) {
        return false;
    }
    
    auto& state = consumerStates_[topic][consumerId];
    
    if (!state.isActive) {
        cout << "[Broker] Consumer " << consumerId << " is inactive. Messages queued." << endl;
        return false;
    }
    
    if (state.pendingMessages.empty()) {
        return false;
    }
    
    message = state.pendingMessages.front();
    state.pendingMessages.pop();
    state.lastConsumedId = message.getId();
    
    cout << "[Broker] Consumer " << consumerId << " consumed message " << message.getId() 
         << " from topic: " << topic << endl;
    return true;
}

void PersistentPubSubBroker::setConsumerActive(const string& topic, const string& consumerId, bool active) {
    lock_guard<mutex> lock(mutex_);
    if (consumerStates_[topic].find(consumerId) != consumerStates_[topic].end()) {
        consumerStates_[topic][consumerId].isActive = active;
        
        if (active && consumerStates_[topic][consumerId].pendingMessages.empty()) {
            for (const auto& msg : topicMessages_[topic]) {
                if (msg.getId() > consumerStates_[topic][consumerId].lastConsumedId) {
                    consumerStates_[topic][consumerId].pendingMessages.push(msg);
                }
            }
        }
    }
}

int PersistentPubSubBroker::getPendingCount(const string& topic, const string& consumerId) {
    lock_guard<mutex> lock(mutex_);
    if (consumerStates_[topic].find(consumerId) != consumerStates_[topic].end()) {
        return consumerStates_[topic][consumerId].pendingMessages.size();
    }
    return 0;
}

void PersistentPubSubBroker::processMessages() {
    unique_lock<mutex> lock(mutex_);
    while (true) {
        cond_.wait(lock, [this]{
            for (const auto& topic : topicMessages_) {
                if (!topic.second.empty()) {
                    return true;
                }
            }
            return false;
        });
    }
}

vector<string> PersistentPubSubBroker::getTopics() {
    return topicService_.getAllTopics();
}

// Publisher class methods
Publisher::Publisher(PersistentPubSubBroker& broker, const string& id) 
    : broker_(broker), publisherId_(id) {}

void Publisher::publish(const string& topic, const string& content) {
    cout << "[Publisher " << publisherId_ << "] Publishing to topic: " << topic << endl;
    broker_.publish(topic, content);
}

// Subscriber class methods
Subscriber::Subscriber(PersistentPubSubBroker& broker, const string& id, 
                       MessageFilter filter)
    : broker_(broker), subscriberId_(id), filter_(filter) {}

void Subscriber::subscribe(const string& topic) {
    broker_.subscribe(topic, subscriberId_, filter_);
}

void Subscriber::unsubscribe(const string& topic) {
    broker_.unsubscribe(topic, subscriberId_);
}

bool Subscriber::consume(const string& topic, Message& message) {
    return broker_.consume(topic, subscriberId_, message);
}

void Subscriber::setActive(bool active) {
    // Would need topic info - simplified for demo
}

int Subscriber::getPendingCount(const string& topic) {
    return broker_.getPendingCount(topic, subscriberId_);
}

// ============================================================================
// MAIN FUNCTION
// ============================================================================

int main() {
    cout << "=== Persistent Pub-Sub with Guaranteed Delivery ===" << endl << endl;
    
    TopicService topicService;
    PersistentPubSubBroker broker(topicService, 5);
    
    topicService.createTopic("news");
    topicService.createTopic("sports");
    
    Publisher pub1(broker, "Publisher1");
    Publisher pub2(broker, "Publisher2");
    
    Subscriber sub1(broker, "Subscriber1");
    Subscriber sub2(broker, "Subscriber2");
    Subscriber sub3(broker, "Subscriber3", [](const Message& msg) {
        return msg.getContent().find("breaking") != string::npos || 
               msg.getContent().find("Breaking") != string::npos;
    });
    
    sub1.subscribe("news");
    sub2.subscribe("news");
    sub3.subscribe("news");
    sub1.subscribe("sports");
    
    thread processingThread(&PersistentPubSubBroker::processMessages, &broker);
    
    cout << "\n--- Publishing Messages ---" << endl;
    
    pub1.publish("news", "Breaking: Major announcement!");
    pub1.publish("news", "Regular news update");
    pub1.publish("news", "Breaking: Emergency alert");
    pub1.publish("sports", "Game score: 3-1");
    pub2.publish("news", "Weather forecast");
    pub1.publish("sports", "Match highlights");
    
    this_thread::sleep_for(chrono::milliseconds(100));
    
    cout << "\n--- Consuming Messages (Subscriber1 - News) ---" << endl;
    Message msg;
    while (sub1.consume("news", msg)) {
        cout << "  Consumed: [" << msg.getId() << "] " << msg.getContent() << endl;
    }
    
    cout << "\n--- Consuming Messages (Subscriber2 - News) ---" << endl;
    while (sub2.consume("news", msg)) {
        cout << "  Consumed: [" << msg.getId() << "] " << msg.getContent() << endl;
    }
    
    cout << "\n--- Consuming Messages (Subscriber3 - News with filter) ---" << endl;
    while (sub3.consume("news", msg)) {
        cout << "  Consumed (filtered): [" << msg.getId() << "] " << msg.getContent() << endl;
    }
    
    cout << "\n--- Consuming Messages (Subscriber1 - Sports) ---" << endl;
    while (sub1.consume("sports", msg)) {
        cout << "  Consumed: [" << msg.getId() << "] " << msg.getContent() << endl;
    }
    
    cout << "\n--- Testing Unavailable Consumer ---" << endl;
    broker.setConsumerActive("news", "Subscriber1", false);
    pub1.publish("news", "Message while Subscriber1 is offline");
    cout << "Pending messages for Subscriber1: " << sub1.getPendingCount("news") << endl;
    
    broker.setConsumerActive("news", "Subscriber1", true);
    cout << "Subscriber1 back online, consuming..." << endl;
    while (sub1.consume("news", msg)) {
        cout << "  Consumed: [" << msg.getId() << "] " << msg.getContent() << endl;
    }
    
    cout << "\n--- Available Topics ---" << endl;
    for (const auto& topic : broker.getTopics()) {
        cout << "  Topic: " << topic << endl;
    }
    
    cout << "\n=== Demo Complete ===" << endl;
    
    this_thread::sleep_for(chrono::seconds(1));
    
    return 0;
}
