# Video Script 2: Implementing Synchronous Pub-Sub in C++

## [0:00 - 0:30] Introduction & Recap

**Script:**
"Welcome back! In the last video, we learned what pub-sub is and the difference between synchronous and asynchronous processing. Today, we're going to implement our first synchronous pub-sub system in C++. This will be our FOUNDATION CODE - the base implementation that we'll evolve in the next videos. Let's dive in!"

**Visual:**
- Title card: "Building Pub-Sub in C++ - Part 2: Synchronous Implementation"
- Subtitle: "Foundation Code - Base for Evolution"
- Quick recap diagram

---

## [0:30 - 1:30] Project Setup

**Script:**
"Let's start by creating our project. We'll need a few standard C++ headers for this implementation."

**Visual:**
- Show new file: `pubsub_sync.cpp`
- IDE/code editor view

**Code:**
```cpp
#include <iostream>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>

using namespace std;
```

**Script:**
"We'll use `unordered_map` for efficient topic lookups, `queue` for message storage, and `vector` to store subscribers. Now let's design our classes."

---

## [1:30 - 3:00] Designing the Message Class

**Script:**
"First, we need a Message class to represent our data. It's simple - just a wrapper around a string for now."

**Visual:**
- Code editor, typing the Message class

**Code:**
```cpp
class Message {
    string message;
public:
    Message(string message) : message(message) {}
    string getMessage() const { return message; }
};
```

**Script:**
"Notice we're using a simple string for the message content. In a real system, you might have JSON, binary data, or structured objects. But for learning, this keeps it simple. The `getMessage()` method allows subscribers to read the message content."

---

## [3:00 - 5:30] The Broker Class - Heart of Pub-Sub

**Script:**
"The Broker is the central component that manages topics and subscribers. Let's look at its structure."

**Visual:**
- Code editor showing Broker class declaration

**Code:**
```cpp
class Subscriber; // Forward declaration

class Broker {
    unordered_map<string, queue<Message*>> topics;
    unordered_map<string, vector<Subscriber*>> subscribers;
public:
    void subscribe(const string &topic, Subscriber *sub);
    void publish(const string &topic, Message *message);
};
```

**Script:**
"Let me break this down. We have two data structures:"

**Visual:**
- Highlight `topics` map
**Script:** "`topics` maps topic names to queues of messages. This stores messages for each topic."

**Visual:**
- Highlight `subscribers` map
**Script:** "`subscribers` maps topic names to lists of subscribers. This tracks who's listening to what."

**Script:**
"We need a forward declaration for Subscriber because Broker and Subscriber reference each other. This is a common pattern in C++."

---

## [5:30 - 7:00] Publisher Class

**Script:**
"Now let's create the Publisher class. It's straightforward - it just holds a reference to the broker and forwards publish requests."

**Visual:**
- Code editor showing Publisher class

**Code:**
```cpp
class Publisher {
    Broker *broker;
public:
    Publisher(Broker &broker) : broker(&broker) {}
    void publish(const string &topic, Message *message) {
        broker->publish(topic, message);
    }
};
```

**Script:**
"The Publisher stores a pointer to the broker. When we call `publish()`, it delegates to the broker. This separation of concerns makes our code cleaner and more maintainable."

---

## [7:00 - 9:00] Subscriber Class

**Script:**
"Similarly, the Subscriber class holds a broker reference and can subscribe to topics."

**Visual:**
- Code editor showing Subscriber class

**Code:**
```cpp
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
```

**Script:**
"The `subscribe()` method registers this subscriber with the broker. The `receive()` method is called by the broker when a message arrives. Notice it's a callback - the broker calls this method directly. This is the synchronous part - the broker waits for `receive()` to complete before moving to the next subscriber."

---

## [9:00 - 12:00] Implementing Broker Methods

**Script:**
"Now let's implement the Broker's methods. First, the `subscribe()` method:"

**Visual:**
- Code editor showing subscribe implementation

**Code:**
```cpp
void Broker::subscribe(const string &topic, Subscriber *sub) {
    subscribers[topic].push_back(sub);
}
```

**Script:**
"This is simple - we just add the subscriber to the list for that topic. If the topic doesn't exist yet, `unordered_map` creates it automatically. That's convenient!"

**Script:**
"Now the crucial part - the `publish()` method:"

**Visual:**
- Code editor showing publish implementation

**Code:**
```cpp
void Broker::publish(const string &topic, Message *message) {
    topics[topic].push(message);
    for (auto &sub : subscribers[topic]) {
        sub->receive(message, topic);
    }
}
```

**Script:**
"Here's what happens: First, we push the message into the topic's queue. Then, we iterate through all subscribers for this topic and call their `receive()` method. This is synchronous - we wait for each subscriber to process the message before moving to the next one."

**Visual:**
- Animation showing:
  1. Message arrives
  2. Added to queue
  3. Subscriber1.receive() called → waits
  4. Subscriber2.receive() called → waits
  5. Continue

**Script:**
"If Subscriber1 takes 5 seconds to process, Subscriber2 waits 5 seconds. That's the synchronous behavior we discussed in the first video."

---

## [12:00 - 14:30] Complete Example - Main Function

**Script:**
"Let's put it all together with a complete example:"

**Visual:**
- Code editor showing main function

**Code:**
```cpp
int main() {
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    pub.publish("A", new Message("Hello, Topic A!"));
    
    return 0;
}
```

**Script:**
"Let's trace through this: We create a broker, a publisher, and two subscribers. Both subscribers subscribe to topic 'A'. When we publish a message to topic 'A', both subscribers receive it immediately. Let's run it!"

**Visual:**
- Terminal output:
```
Received message: Hello, Topic A!, from topic: A
Received message: Hello, Topic A!, from topic: A
```

**Script:**
"Perfect! Both subscribers received the message. Notice they both printed it - that's because the broker called `receive()` on each one synchronously."

---

## [14:30 - 16:00] Demonstrating Synchronous Behavior

**Script:**
"Let's modify the `receive()` method to show the blocking behavior more clearly:"

**Visual:**
- Code editor showing modified receive

**Code:**
```cpp
void receive(const Message *message, const string &topic) {
    cout << "Subscriber processing message..." << endl;
    // Simulate some work
    this_thread::sleep_for(chrono::seconds(2));
    cout << "Received message: " << message->getMessage() 
         << ", from topic: " << topic << endl;
}
```

**Script:**
"Now if we run this, you'll see Subscriber1 processes for 2 seconds, then Subscriber2 processes for 2 seconds. The publisher waits for all of this to complete. That's synchronous behavior!"

**Visual:**
- Terminal output with timestamps showing delays

---

## [16:00 - 17:30] Limitations of Synchronous Approach

**Script:**
"This synchronous approach has some problems:"

**Visual:**
- Bullet points:
  - Publisher blocks waiting for all subscribers
  - Slow subscribers delay everyone
  - Not scalable with many subscribers
  - No true decoupling

**Script:**
"If you have 100 subscribers and one is slow, everyone waits. In production systems, this doesn't work well. That's why we need asynchronous processing, which we'll cover in the next video!"

---

## [17:30 - 18:00] What We Learned & Next Steps

**Script:**
"Today we built a working synchronous pub-sub system. We learned:"

**Visual:**
- Summary:
  - Message class for data
  - Broker manages topics and subscribers
  - Publisher sends messages
  - Subscriber receives messages
  - Synchronous = blocking behavior

**Script:**
"In the next video, we'll take THIS EXACT CODE and evolve it. We'll modify the `publish()` method to remove the blocking behavior and add a new `processMessages()` method. This will solve the blocking problem and make our system much more scalable. The beauty is - we're building on what we have, not starting from scratch! Don't forget to like, subscribe, and hit the bell for notifications!"

**Visual:**
- Subscribe reminder
- Next video preview

**Script:**
"Thanks for watching! See you next time!"

---

## Full Code Reference

**Script:**
"For your reference, here's the complete code we built today:"

**Visual:**
- Full code display (all classes together)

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
    for (auto &sub : subscribers[topic]) {
        sub->receive(message, topic);
    }
}

int main() {
    Broker broker;
    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    pub.publish("A", new Message("Hello, Topic A!"));
    
    return 0;
}
```

---

## Production Notes

- **Duration:** ~18 minutes
- **Visuals needed:**
  - Code editor with syntax highlighting
  - Terminal output
  - Animation showing synchronous flow
  - Diagrams showing blocking behavior
- **Code:** Full implementation shown step by step
- **Tone:** Educational, hands-on, building on previous video
- **Pacing:** Slow enough to follow along, fast enough to stay engaged

