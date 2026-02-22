# Video Script 6: Persistent Pub-Sub with Guaranteed Delivery

## [0:00 - 0:30] Introduction & Challenge

**Script:**
"Welcome to video 6! We've built a great multithreaded pub-sub system, but now we have a real-world challenge: implement a persistent pub-sub queue with guaranteed delivery. Every message must reach every subscriber, even if they're offline. Today, we'll evolve our Video 5 code to solve this challenge!"

**Visual:**
- Title card: "Building Pub-Sub in C++ - Part 6: Persistent with Guaranteed Delivery"
- Subtitle: "Evolving from Video 5 - Solving Real-World Requirements"
- Challenge requirements on screen

---

## [0:30 - 2:00] The Challenge Requirements

**Script:**
"Let's understand what we need to build:"

**Visual:**
- Requirements list:
  - ✅ Guaranteed delivery to all consumers
  - ✅ Maintain consumption state per consumer
  - ✅ Message ordering per consumer
  - ✅ Filtered message consumption
  - ✅ Handle unavailable consumers
  - ✅ Topic service component
  - ✅ Disk persistence when queue is full
  - ✅ Message copies for faster serving

**Script:**
"This is a production-grade system! We need to track what each consumer has received, handle offline consumers, and persist to disk. The good news? We can evolve our Video 5 code - we don't need to start over!"

---

## [2:00 - 4:00] Evolution Strategy

**Script:**
"Here's our evolution strategy from Video 5:"

**Visual:**
- Evolution diagram:
  ```
  Video 5: Multithreaded Pub-Sub
    ├─ Thread-safe Broker ✅
    ├─ Multithreading ✅
    └─ Basic message queue ✅
  
  Video 6: Add to Video 5:
    ├─ Consumer state tracking (NEW)
    ├─ Guaranteed delivery (ENHANCE)
    ├─ Message filtering (NEW)
    ├─ Disk persistence (NEW)
    ├─ Topic Service (NEW)
    └─ Unavailable consumer handling (NEW)
  ```

**Script:**
"We'll keep the thread-safe, multithreaded foundation from Video 5. We're adding new features, not replacing the core. This is proper code evolution!"

---

## [4:00 - 6:00] Enhanced Message Structure

**Script:**
"First, let's enhance our Message class. In Video 5, it was just a string. Now we need IDs and timestamps for tracking:"

**Visual:**
- Code editor showing enhanced Message class

**Code:**
```cpp
class Message {
    int id;  // NEW: For tracking
    string topic;
    string content;
    long timestamp;  // NEW: For ordering
public:
    Message(int i, const string& t, const string& c) 
        : id(i), topic(t), content(c) {
        timestamp = time(nullptr);
    }
    // Serialization for disk persistence
    string serialize() const { ... }
    static Message deserialize(const string& data) { ... }
};
```

**Script:**
"We added an ID for tracking which messages each consumer has received, and a timestamp for ordering. We also added serialization methods for disk persistence. This is evolution - we're enhancing, not replacing!"

---

## [6:00 - 9:00] Consumer State Tracking - The Key Innovation

**Script:**
"This is the KEY innovation - ConsumerState. In Video 5, we didn't track what each consumer received. Now we need to!"

**Visual:**
- Code editor showing ConsumerState struct

**Code:**
```cpp
struct ConsumerState {
    string consumerId;
    string topic;
    int lastConsumedId;  // Track last consumed message
    queue<Message> pendingMessages;  // Messages waiting for this consumer
    bool isActive;  // Is consumer available?
};
```

**Script:**
"This struct tracks everything we need per consumer: what they've consumed, what's pending, and whether they're online. Each consumer has their own state - that's how we guarantee delivery!"

**Visual:**
- Diagram showing:
  - Topic "news" with 3 messages
  - Consumer1: consumed 0, 1, pending: 2
  - Consumer2: consumed 0, pending: 1, 2
  - Consumer3: offline, pending: 0, 1, 2

**Script:**
"See? Each consumer has their own queue. Consumer3 is offline, but messages are queued for when they come back. That's guaranteed delivery!"

---

## [9:00 - 12:00] Topic Service Component

**Script:**
"Now let's add the Topic Service - a separate component for topic management, as required:"

**Visual:**
- Code editor showing TopicService class

**Code:**
```cpp
class TopicService {
    unordered_map<string, bool> topics_;
    mutex mutex_;  // Thread-safe from Video 5 patterns
public:
    void createTopic(const string& topic);
    bool topicExists(const string& topic);
    vector<string> getAllTopics();
};
```

**Script:**
"Notice we're using the same thread-safety patterns from Video 5 - mutex protection. The Topic Service is a separate component that manages topics. The Broker uses it, but doesn't own it. This is good separation of concerns!"

---

## [12:00 - 16:00] Enhanced Broker - Building on Video 5

**Script:**
"Now let's evolve the Broker from Video 5. We keep the thread-safe structure, but enhance it:"

**Visual:**
- Side-by-side comparison:
  - Left: Video 5 Broker (simple queue)
  - Right: Video 6 Broker (enhanced with state tracking)

**Code:**
```cpp
class PersistentPubSubBroker {
    TopicService& topicService_;  // NEW: Use TopicService
    unordered_map<string, vector<Message>> topicMessages_;  // Changed from queue
    unordered_map<string, unordered_map<string, ConsumerState>> consumerStates_;  // NEW!
    mutex mutex_;  // Same as Video 5
    condition_variable cond_;  // Same as Video 5
    // ... disk persistence members
};
```

**Script:**
"See the evolution? We kept `mutex_` and `cond_` from Video 5 - same thread-safety! We changed the message storage from `queue<Message*>` to `vector<Message>` for persistence. And we added `consumerStates_` to track each consumer. Same foundation, enhanced functionality!"

---

## [16:00 - 20:00] Enhanced Publish Method

**Script:**
"Let's look at the evolved `publish()` method:"

**Visual:**
- Code editor showing publish implementation

**Code:**
```cpp
void publish(const string& topic, const string& content) {
    lock_guard<mutex> lock(mutex_);  // Same pattern from Video 5!
    
    // NEW: Use TopicService
    if (!topicService_.topicExists(topic)) {
        topicService_.createTopic(topic);
    }
    
    // NEW: Create message with ID
    Message msg(nextMessageId_++, topic, content);
    
    // Store message
    topicMessages_[topic].push_back(msg);
    
    // NEW: Update ALL consumer states
    for (auto& [consumerId, state] : consumerStates_[topic]) {
        state.pendingMessages.push(msg);  // Guaranteed delivery!
    }
    
    cond_.notify_all();  // Same as Video 5!
}
```

**Script:**
"Notice we kept the mutex pattern from Video 5! The key addition: we push the message to EVERY consumer's pending queue. That's how we guarantee delivery - each consumer has their own copy of messages to consume!"

---

## [20:00 - 24:00] Enhanced Subscribe with Filtering

**Script:**
"Now the `subscribe()` method - this is where filtering comes in:"

**Visual:**
- Code editor showing subscribe with filter

**Code:**
```cpp
string subscribe(const string& topic, const string& consumerId, 
                MessageFilter filter = nullptr) {
    lock_guard<mutex> lock(mutex_);  // Thread-safe from Video 5
    
    // NEW: Create consumer state
    consumerStates_[topic][consumerId] = ConsumerState(consumerId, topic);
    
    // NEW: Initialize pending messages (with filter!)
    for (const auto& msg : topicMessages_[topic]) {
        if (!filter || filter(msg)) {  // Apply filter if provided
            consumerStates_[topic][consumerId].pendingMessages.push(msg);
        }
    }
}
```

**Script:**
"When a consumer subscribes, we create their state and populate their pending queue. If they provide a filter, we only add messages that match. This is powerful - consumers can subscribe to specific message types!"

**Visual:**
- Example filter:
```cpp
Subscriber sub3(broker, "Subscriber3", [](const Message& msg) {
    return msg.getContent().find("breaking") != string::npos;
});
```

**Script:**
"This subscriber only gets messages containing 'breaking'. The filter is applied when subscribing and when new messages arrive!"

---

## [24:00 - 28:00] Guaranteed Delivery - The Consume Method

**Script:**
"This is where guaranteed delivery happens - the `consume()` method:"

**Visual:**
- Code editor showing consume method

**Code:**
```cpp
bool consume(const string& topic, const string& consumerId, Message& message) {
    lock_guard<mutex> lock(mutex_);  // Thread-safe!
    
    auto& state = consumerStates_[topic][consumerId];
    
    // NEW: Handle unavailable consumers
    if (!state.isActive) {
        return false;  // Messages stay queued!
    }
    
    if (state.pendingMessages.empty()) {
        return false;
    }
    
    // Guaranteed delivery - consumer gets their message
    message = state.pendingMessages.front();
    state.pendingMessages.pop();
    state.lastConsumedId = message.getId();  // Track consumption
    
    return true;
}
```

**Script:**
"Each consumer has their own queue. When they consume, they get the next message from THEIR queue. If they're offline, messages stay queued. When they come back online, they get all missed messages. That's guaranteed delivery!"

**Visual:**
- Timeline showing:
  1. Consumer offline
  2. Messages published → queued for consumer
  3. Consumer comes online
  4. Consumer consumes all queued messages

---

## [28:00 - 32:00] Disk Persistence

**Script:**
"Now for disk persistence - when memory is full, we write to disk:"

**Visual:**
- Code editor showing disk persistence methods

**Code:**
```cpp
void writeToDisk(const string& topic, const Message& msg) {
    string filename = getTopicFilePath(topic);
    ofstream file(filename, ios::app);
    if (file.is_open()) {
        file << msg.serialize() << "\n";  // Write serialized message
        file.close();
    }
}

vector<Message> readFromDisk(const string& topic) {
    // Read and deserialize messages
}
```

**Script:**
"When the in-memory queue exceeds `maxInMemorySize_`, we write messages to disk. When a consumer subscribes and memory is empty, we restore from disk. This handles the case where consumers are offline for a long time!"

**Visual:**
- Flow diagram:
  ```
  Memory Full? → Write to Disk
  Consumer Subscribes → Memory Empty? → Restore from Disk
  ```

---

## [32:00 - 35:00] Complete Example

**Script:**
"Let's see it all work together:"

**Visual:**
- Code editor showing main function

**Code:**
```cpp
int main() {
    TopicService topicService;  // NEW component
    PersistentPubSubBroker broker(topicService, 5);
    
    // Create subscribers with filters
    Subscriber sub3(broker, "Subscriber3", [](const Message& msg) {
        return msg.getContent().find("breaking") != string::npos;
    });
    
    sub1.subscribe("news");
    
    // Start processing thread (from Video 5!)
    thread processingThread(&PersistentPubSubBroker::processMessages, &broker);
    
    // Publish messages
    pub1.publish("news", "Breaking: Major announcement!");
    
    // Consume messages
    Message msg;
    while (sub1.consume("news", msg)) {
        cout << "Consumed: " << msg.getContent() << endl;
    }
}
```

**Script:**
"Notice we're still using the threading model from Video 5! We just enhanced the functionality. The processing thread still works the same way!"

---

## [35:00 - 38:00] Testing Unavailable Consumers

**Script:**
"Let's test the unavailable consumer feature:"

**Visual:**
- Code editor showing test

**Code:**
```cpp
// Make consumer offline
broker.setConsumerActive("news", "Subscriber1", false);

// Publish messages
pub1.publish("news", "Message while Subscriber1 is offline");

// Check pending count
cout << "Pending: " << sub1.getPendingCount("news") << endl;

// Bring consumer back online
broker.setConsumerActive("news", "Subscriber1", true);

// Consume all missed messages
while (sub1.consume("news", msg)) {
    cout << "Consumed: " << msg.getContent() << endl;
}
```

**Script:**
"Perfect! Messages were queued while the consumer was offline, and they received them all when they came back. That's guaranteed delivery in action!"

---

## [38:00 - 40:00] What We Achieved

**Script:**
"Let's summarize what we built by evolving Video 5:"

**Visual:**
- Evolution summary:
  - ✅ Kept: Thread-safety, multithreading from Video 5
  - ✅ Added: Consumer state tracking
  - ✅ Added: Guaranteed delivery
  - ✅ Added: Message filtering
  - ✅ Added: Disk persistence
  - ✅ Added: Topic Service
  - ✅ Added: Unavailable consumer handling

**Script:**
"We evolved Video 5 into a production-ready persistent pub-sub system! We kept the good parts - thread-safety and multithreading - and added the features needed for guaranteed delivery. This is proper code evolution!"

---

## [40:00 - 41:00] Series Complete!

**Script:**
"We've completed an amazing journey! From basic synchronous pub-sub to a production-ready persistent system with guaranteed delivery. Each video built on the previous one - that's how real software evolves!"

**Visual:**
- Complete evolution timeline:
  1. Video 2: Synchronous (Foundation)
  2. Video 3: Asynchronous (Evolved from 2)
  3. Video 4: Thread-Safe (Evolved from 3)
  4. Video 5: Multithreaded (Evolved from 4)
  5. Video 6: Persistent with Guaranteed Delivery (Evolved from 5)

**Script:**
"If you found this series helpful, please like, subscribe, and hit the notification bell. Thanks for watching, and happy coding!"

**Visual:**
- Subscribe reminder
- Series playlist
- Social media links

---

## Full Code Reference

**Script:**
"Here's the complete persistent pub-sub implementation:"

**Visual:**
- Full code display (key parts highlighted)

---

## Production Notes

- **Duration:** ~41 minutes
- **Visuals needed:**
  - Evolution diagrams (Video 5 → Video 6)
  - Consumer state tracking visualizations
  - Disk persistence flow diagrams
  - Code comparisons (before/after)
  - Thread-safe patterns from Video 5 highlighted
  - Terminal output showing guaranteed delivery
- **Code:** Full implementation showing evolution from Video 5
- **Tone:** Problem-solving, building production features, celebrating evolution
- **Pacing:** Medium - explaining complex features while maintaining engagement
- **Key concepts:** Consumer state, guaranteed delivery, filtering, disk persistence, evolution

