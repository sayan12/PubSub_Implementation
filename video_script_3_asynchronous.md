# Video Script 3: Making Pub-Sub Asynchronous

## [0:00 - 0:30] Introduction & Problem Statement

**Script:**
"Welcome back! In the last video, we built a synchronous pub-sub system - that's our foundation code. Remember the problem? Publishers block waiting for all subscribers to finish. Today, we're going to EVOLVE that code by making it asynchronous. We'll take the code from video 2 and modify it - no need to start over! Let's decouple publishing from message processing!"

**Visual:**
- Title card: "Building Pub-Sub in C++ - Part 3: Asynchronous Implementation"
- Subtitle: "Evolving from Video 2"
- Side-by-side comparison: Sync (blocking) vs Async (non-blocking)
- Show code from video 2 → arrow → code from video 3

---

## [0:30 - 2:00] The Problem with Synchronous

**Script:**
"Let's quickly recap the problem with our synchronous implementation:"

**Visual:**
- Code from previous video showing blocking behavior
- Timeline showing publisher waiting

**Script:**
"When we publish a message, the broker immediately calls `receive()` on all subscribers and waits. If a subscriber takes 5 seconds, the publisher waits 5 seconds. This is terrible for performance!"

**Visual:**
- Animation:
  ```
  Publisher: publish() ──┐
                         │
  Subscriber1: receive() ─┤ (5 seconds)
  Subscriber2: receive() ─┤ (5 seconds)
                         │
  Publisher: continues ──┘ (after 10 seconds!)
  ```

**Script:**
"We need to decouple these operations. The solution? Queue messages and process them separately!"

---

## [2:00 - 4:00] The Asynchronous Solution

**Script:**
"In asynchronous processing, when a message is published, we just add it to a queue and return immediately. Then, we process messages separately using a dedicated method. This way, publishers never block!"

**Visual:**
- New flow diagram:
  ```
  Publisher: publish() ──► Queue ──► Return immediately ✅
  
  (Separate processing)
  processMessages() ──► Read from queue ──► Notify subscribers
  ```

**Script:**
"The key insight: publishing and processing are now two separate operations. Publishers are fast, and processing happens independently."

---

## [4:00 - 6:00] Modifying the Broker Class

**Script:**
"Let's take the Broker class from video 2 and modify it. The structure stays mostly the same, but we'll add a `processMessages()` method. This is evolution - we're building on what we have!"

**Visual:**
- Code editor showing Broker class from video 2
- Arrow/transition animation
- Code editor showing updated Broker class with new method

**Code:**
```cpp
class Broker {
    unordered_map<string, queue<Message*>> topics;
    unordered_map<string, vector<Subscriber*>> subscribers;
public:
    void subscribe(const string &topic, Subscriber *sub);
    void publish(const string &topic, Message *message);
    void processMessages();  // NEW: Process queued messages
};
```

**Script:**
"Notice we added `processMessages()`. This method will handle notifying subscribers. Now let's update the `publish()` method:"

---

## [6:00 - 8:00] Updating the Publish Method

**Script:**
"Now here's the key evolution - let's look at the `publish()` method from video 2 and modify it. In video 2, it did two things: queued the message AND notified subscribers. Now we're going to REMOVE the subscriber notification part - that's what makes it asynchronous!"

**Visual:**
- Side-by-side comparison:
  - Left: Video 2 code (with subscriber notification loop)
  - Right: Video 3 code (just queuing)
  - Highlight what was removed

**Code:**
```cpp
void Broker::publish(const string &topic, Message *message) {
    topics[topic].push(message);
    // REMOVED: The for-loop that immediately notified subscribers
}
```

**Script:**
"See what we did? We took the code from video 2 and REMOVED the subscriber notification loop. That's it! Now we just push the message to the queue and return. No subscriber notification here. The publisher returns immediately - no blocking! The notification logic will move to our new method."

**Visual:**
- Animation showing:
  1. Message arrives
  2. Added to queue instantly
  3. Function returns immediately
  4. Publisher continues

**Script:**
"This is the asynchronous part - publishing is now a fire-and-forget operation!"

---

## [8:00 - 12:00] Implementing processMessages()

**Script:**
"Now for the magic - the `processMessages()` method. This is BRAND NEW - it didn't exist in video 2. But guess what? It contains the logic we REMOVED from `publish()` - the subscriber notification part! This is how we evolve code - we move logic around to achieve better design."

**Visual:**
- Code editor showing processMessages implementation
- Highlight: "This logic was in publish() in video 2"

**Code:**
```cpp
void Broker::processMessages() {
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
```

**Script:**
"Let me break this down: We iterate through all topics. For each topic, we process all messages in its queue. For each message, we notify all subscribers. Once a message is processed, we remove it from the queue with `pop()`."

**Visual:**
- Step-by-step animation:
  1. Loop through topics
  2. For each topic, check queue
  3. While queue not empty:
     - Get front message
     - Notify all subscribers
     - Remove message from queue

**Script:**
"Notice we're still calling `receive()` synchronously on subscribers, but now this happens separately from publishing. The publisher doesn't wait!"

---

## [12:00 - 14:30] Updated Main Function

**Script:**
"Now let's update our main function to use the new asynchronous approach:"

**Visual:**
- Code editor showing updated main

**Code:**
```cpp
int main() {
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    pub.publish("A", new Message("Hello, Topic A!"));

    broker.processMessages();  // Process queued messages
    
    return 0;
}
```

**Script:**
"Notice the key difference: We call `publish()` first, which returns immediately. Then we explicitly call `processMessages()` to handle the queued message. This separation is what makes it asynchronous!"

**Visual:**
- Terminal output (same as before):
```
Received message: Hello, Topic A!, from topic: A
Received message: Hello, Topic A!, from topic: A
```

**Script:**
"The output looks the same, but the behavior is different. The publisher doesn't wait!"

---

## [14:30 - 17:00] Demonstrating the Difference

**Script:**
"Let's create a more dramatic example to show the difference:"

**Visual:**
- Code editor showing enhanced example

**Code:**
```cpp
int main() {
    Broker broker;
    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    cout << "Publishing message..." << endl;
    pub.publish("A", new Message("Hello, Topic A!"));
    cout << "Publish returned immediately!" << endl;
    
    // Do other work...
    cout << "Doing other work..." << endl;
    
    // Process messages when ready
    cout << "Now processing messages..." << endl;
    broker.processMessages();
    
    return 0;
}
```

**Visual:**
- Terminal output:
```
Publishing message...
Publish returned immediately!
Doing other work...
Now processing messages...
Received message: Hello, Topic A!, from topic: A
Received message: Hello, Topic A!, from topic: A
```

**Script:**
"See? The publish call returns immediately, we can do other work, and then process messages when we're ready. This is the power of asynchronous processing!"

---

## [17:00 - 19:00] Multiple Messages Example

**Script:**
"Let's see how it handles multiple messages:"

**Visual:**
- Code editor showing multiple publishes

**Code:**
```cpp
int main() {
    Broker broker;
    Publisher pub(broker);
    Subscriber sub1(broker);

    sub1.subscribe("A");

    // Publish multiple messages quickly
    pub.publish("A", new Message("Message 1"));
    pub.publish("A", new Message("Message 2"));
    pub.publish("A", new Message("Message 3"));
    
    cout << "All messages published!" << endl;
    
    // Process all at once
    broker.processMessages();
    
    return 0;
}
```

**Visual:**
- Terminal output:
```
All messages published!
Received message: Message 1, from topic: A
Received message: Message 2, from topic: A
Received message: Message 3, from topic: A
```

**Script:**
"Perfect! All three messages were queued quickly, then processed together. This shows how we can batch operations - publish many messages, then process them all at once."

---

## [19:00 - 20:30] Benefits of Asynchronous Approach

**Script:**
"So what did we gain?"

**Visual:**
- Comparison table:
  | Synchronous | Asynchronous |
  |------------|--------------|
  | Publisher blocks | Publisher returns immediately |
  | Slow subscribers delay publisher | Publisher unaffected |
  | Tight coupling | Decoupled operations |
  | Hard to scale | Easy to scale |

**Script:**
"Publishers are now non-blocking. They can publish messages as fast as they want without waiting. Processing happens separately, so slow subscribers don't affect publishers. This is much better for performance!"

---

## [20:30 - 21:30] Current Limitations

**Script:**
"But we still have a problem. What if multiple threads try to publish or process messages simultaneously?"

**Visual:**
- Diagram showing race conditions:
  - Thread 1: Publishing
  - Thread 2: Processing
  - Both accessing queue → Race condition!

**Script:**
"Without proper synchronization, we can have race conditions - data corruption, lost messages, crashes. That's what we'll fix in the next video with mutexes and thread safety!"

---

## [21:30 - 22:00] What We Learned & Next Steps

**Script:**
"Today we transformed our synchronous pub-sub into an asynchronous one. Key takeaways:"

**Visual:**
- Summary:
  - Decoupled publishing from processing
  - Publishers don't block
  - Messages queued and processed separately
  - Better performance and scalability
  - Still need thread safety (next video!)

**Script:**
"In the next video, we'll add mutexes to make this thread-safe. This is crucial for real-world applications where multiple threads publish and process messages simultaneously. Don't forget to like and subscribe!"

**Visual:**
- Subscribe reminder
- Next video preview

**Script:**
"Thanks for watching! See you in the next video!"

---

## Full Code Reference

**Script:**
"Here's the complete asynchronous implementation:"

**Visual:**
- Full code display

**Code:**
```cpp
#include <iostream>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>

using namespace std;

class Subscriber; // Forward declaration

class Message {
    string message;
public:
    Message(string message) : message(message) {}
    string getMessage() const { return message; }
};

class Broker {
    unordered_map<string, queue<Message*>> topics;
    unordered_map<string, vector<Subscriber*>> subscribers;
public:
    void subscribe(const string &topic, Subscriber *sub);
    void publish(const string &topic, Message *message);
    void processMessages();
};

class Publisher {
    Broker *broker;
public:
    Publisher(Broker &broker) : broker(&broker) {}
    void publish(const string &topic, Message *message) {
        broker->publish(topic, message);
    }
};

class Subscriber {
    Broker *broker;
public:
    Subscriber(Broker &broker) : broker(&broker) {}
    void subscribe(const string &topic) {
        broker->subscribe(topic, this);
    }
    void receive(const Message *message, const string &topic) {
        cout << "Received message: " << message->getMessage() 
             << ", from topic: " << topic << endl;
    }
};

void Broker::subscribe(const string &topic, Subscriber *sub) {
    subscribers[topic].push_back(sub);
}

void Broker::publish(const string &topic, Message *message) {
    topics[topic].push(message);
}

void Broker::processMessages() {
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

int main() {
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    pub.publish("A", new Message("Hello, Topic A!"));

    broker.processMessages();
    
    return 0;
}
```

---

## Production Notes

- **Duration:** ~22 minutes
- **Visuals needed:**
  - Code editor with syntax highlighting
  - Comparison diagrams (sync vs async)
  - Flow animations showing decoupling
  - Terminal output
  - Race condition visualization (teaser for next video)
- **Code:** Full implementation with clear before/after comparisons
- **Tone:** Problem-solving, educational, building complexity gradually
- **Pacing:** Medium - explaining concepts clearly while maintaining engagement

