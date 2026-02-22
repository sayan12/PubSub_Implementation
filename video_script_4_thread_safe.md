# Video Script 4: Making Pub-Sub Thread-Safe with Mutex

## [0:00 - 0:30] Introduction & The Thread Safety Problem

**Script:**
"Welcome back! We've built an asynchronous pub-sub system in video 3, but there's a critical issue: it's not thread-safe. If multiple threads publish or process messages simultaneously, we get race conditions. Today, we're going to EVOLVE the code from video 3 by adding mutex protection. We're not rewriting - we're enhancing what we have! Let's make our system thread-safe!"

**Visual:**
- Title card: "Building Pub-Sub in C++ - Part 4: Thread Safety with Mutex"
- Subtitle: "Evolving from Video 3"
- Animation showing race condition (two threads accessing queue simultaneously, data corruption)
- Show evolution: Video 3 code → add mutex → Video 4 code

---

## [0:30 - 2:30] Understanding the Problem

**Script:**
"Let's understand why our current code isn't thread-safe. Imagine this scenario:"

**Visual:**
- Timeline showing two threads:
  ```
  Thread 1: publish() ──► Check queue size
  Thread 2: processMessages() ──► Check queue size
  Thread 1: Push message ──► (Race condition!)
  Thread 2: Pop message ──► (Race condition!)
  ```

**Script:**
"Both threads are accessing the same queue without synchronization. This can lead to:"

**Visual:**
- Bullet points:
  - Data corruption
  - Lost messages
  - Crashes
  - Undefined behavior

**Script:**
"These are serious bugs that are hard to reproduce and debug. The solution? Mutex - a mutual exclusion lock that ensures only one thread accesses shared data at a time."

---

## [2:30 - 4:00] What is a Mutex?

**Script:**
"A mutex is like a bathroom key. Only one person can have it at a time. When you're done, you return it so someone else can use it."

**Visual:**
- Simple analogy animation:
  - Person 1 takes key → enters bathroom
  - Person 2 waits (can't enter)
  - Person 1 returns key
  - Person 2 takes key → enters bathroom

**Script:**
"In programming, a mutex protects a critical section - code that accesses shared data. Only one thread can hold the mutex at a time, ensuring safe access."

**Visual:**
- Code snippet:
```cpp
mutex m;
// Thread 1
m.lock();
// Access shared data - safe!
m.unlock();

// Thread 2
m.lock();
// Access shared data - safe!
m.unlock();
```

**Script:**
"But manually locking and unlocking is error-prone. If you forget to unlock, you get a deadlock. That's why C++ provides `lock_guard` and `unique_lock` - they automatically unlock when they go out of scope!"

---

## [4:00 - 6:00] Adding Mutex to Broker

**Script:**
"Let's take the Broker class from video 3 and add thread safety. We need to include the mutex header and add mutex members. The rest of the structure stays the same - we're just adding protection!"

**Visual:**
- Code editor showing includes from video 3
- Arrow showing addition of mutex/condition_variable headers
- Code editor showing new includes

**Code:**
```cpp
#include <iostream>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>
#include <mutex>
#include <condition_variable>

using namespace std;
```

**Script:**
"We're including `<mutex>` for mutex support and `<condition_variable>` for efficient waiting - we'll use that later. Now let's add the mutex to the Broker class:"

**Visual:**
- Code editor showing Broker class

**Code:**
```cpp
class Broker {
    unordered_map<string, queue<Message*>> topics;
    unordered_map<string, vector<Subscriber*>> subscribers;
    mutex mutex_;  // NEW: Protects shared data
    condition_variable cond_;  // NEW: For efficient waiting
public:
    void subscribe(const string &topic, Subscriber *sub);
    void publish(const string &topic, Message *message);
    void processMessages();
};
```

**Script:**
"We added `mutex_` to protect our shared data structures - the topics queue and subscribers map. The `condition_variable` will help us wait efficiently for new messages. Notice - we didn't change the existing members! We just added new ones. The Broker structure from video 3 is intact, we're just wrapping it with thread safety. Let's see how to use them!"

---

## [6:00 - 8:30] Making Subscribe Thread-Safe

**Script:**
"First, let's take the `subscribe()` method from video 3 and make it thread-safe. In video 3, it was just one line. Now we wrap it with a mutex lock:"

**Visual:**
- Side-by-side:
  - Left: Video 3 code (simple push_back)
  - Right: Video 4 code (wrapped with lock_guard)
  - Highlight the addition

**Code:**
```cpp
void Broker::subscribe(const string &topic, Subscriber *sub) {
    lock_guard<mutex> lock(mutex_);
    subscribers[topic].push_back(sub);
}
```

**Script:**
"`lock_guard` is perfect here. When we create it, it automatically locks the mutex. When the function returns, `lock_guard` is destroyed and automatically unlocks. Even if an exception occurs, it still unlocks - that's RAII in action!"

**Visual:**
- Animation showing:
  1. Function enters
  2. lock_guard created → mutex locked
  3. Modify subscribers map (safe)
  4. Function returns → lock_guard destroyed → mutex unlocked

**Script:**
"This ensures only one thread can modify the subscribers map at a time. Simple and safe!"

---

## [8:30 - 12:00] Making Publish Thread-Safe

**Script:**
"Now let's evolve the `publish()` method from video 3. In video 3, it was just one line - pushing to the queue. Now we wrap that with a mutex lock and add notification:"

**Visual:**
- Side-by-side:
  - Left: Video 3 code (simple push)
  - Right: Video 4 code (wrapped with lock + notify)
  - Highlight the additions

**Code:**
```cpp
void Broker::publish(const string &topic, Message *message) {
    {
        lock_guard<mutex> lock(mutex_);
        topics[topic].push(message);
    }
    cond_.notify_all();
}
```

**Script:**
"Notice the extra braces? That's intentional. We create a small scope for the `lock_guard`. This way, we lock the mutex, push the message, then immediately unlock. After unlocking, we notify all waiting threads using `notify_all()`."

**Visual:**
- Step-by-step:
  1. Enter function
  2. Create scope → lock mutex
  3. Push message (protected)
  4. Exit scope → unlock mutex
  5. Notify waiting threads

**Script:**
"Why unlock before notifying? Because if we hold the lock while notifying, other threads can't acquire the lock to process the message. This is a common pattern - hold the lock for as short as possible!"

---

## [12:00 - 17:00] Making processMessages Thread-Safe

**Script:**
"This is the most interesting part - evolving `processMessages()` from video 3. The processing logic stays the same, but we wrap it with thread safety. We'll use `unique_lock` instead of `lock_guard` because we need more flexibility for the condition variable:"

**Visual:**
- Side-by-side:
  - Left: Video 3 code (simple processing loop)
  - Right: Video 4 code (wrapped with unique_lock + condition variable)
  - Highlight: "Same logic, just protected!"

**Code:**
```cpp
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
        // Process messages...
    }
}
```

**Script:**
"Let me break this down. `unique_lock` is like `lock_guard` but more flexible - we can unlock and relock it manually. The `cond_.wait()` is special - it unlocks the mutex, waits for a notification, then re-locks when woken up."

**Visual:**
- Animation showing wait behavior:
  1. Lock mutex
  2. Check condition (lambda)
  3. If false: unlock mutex, wait
  4. When notified: re-lock mutex
  5. Check condition again

**Script:**
"The lambda function checks if any topic has messages. If not, we wait. When `publish()` calls `notify_all()`, we wake up, check again, and process messages if available."

**Script:**
"Now let's see the full processing logic:"

**Visual:**
- Complete processMessages implementation

**Code:**
```cpp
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
```

**Script:**
"Once we have messages, we process them all. Notice we're still holding the lock while processing. This is fine for now, but in the next video, we'll optimize this with multithreading. The `while(true)` loop means this runs indefinitely - perfect for a background thread!"

---

## [17:00 - 19:00] Understanding lock_guard vs unique_lock

**Script:**
"Let me clarify the difference between `lock_guard` and `unique_lock`:"

**Visual:**
- Comparison table:
  | lock_guard | unique_lock |
  |------------|-------------|
  | Simple, automatic | More flexible |
  | Can't unlock manually | Can unlock/relock |
  | Good for simple cases | Good for condition variables |
  | Faster (less overhead) | Slightly more overhead |

**Script:**
"`lock_guard` is simpler and faster - use it when you just need to lock for a function's duration. `unique_lock` is more flexible - use it when you need to unlock manually, like with condition variables. Both automatically unlock when destroyed!"

---

## [19:00 - 21:00] Testing Thread Safety

**Script:**
"Let's test our thread-safe implementation. We'll create multiple threads publishing messages:"

**Visual:**
- Code editor showing test code

**Code:**
```cpp
#include <thread>

int main() {
    Broker broker;
    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    // Start processing thread
    thread t(&Broker::processMessages, &broker);

    // Publish from main thread
    pub.publish("A", new Message("Hello, Topic A!"));

    // Wait a bit
    this_thread::sleep_for(chrono::seconds(1));

    t.join();
    return 0;
}
```

**Script:**
"Here we create a separate thread for processing messages. The main thread publishes, and the processing thread handles it. The mutex ensures no race conditions occur!"

**Visual:**
- Terminal output showing messages received correctly

**Script:**
"Perfect! The system works correctly with multiple threads. No crashes, no lost messages, no corruption!"

---

## [21:00 - 22:30] What We Achieved

**Script:**
"Let's summarize what we've accomplished:"

**Visual:**
- Summary:
  - ✅ Thread-safe subscribe (lock_guard)
  - ✅ Thread-safe publish (lock_guard + condition variable)
  - ✅ Thread-safe processing (unique_lock + condition variable)
  - ✅ Efficient waiting (condition variable)
  - ✅ No race conditions

**Script:**
"Our pub-sub system is now thread-safe! Multiple threads can publish and process messages simultaneously without issues. But there's still one optimization - we're processing messages in a single thread. In the next video, we'll use multiple threads for parallel processing!"

---

## [22:30 - 23:00] Next Steps

**Script:**
"In the final video, we'll add true multithreading - multiple threads processing messages in parallel. This will give us maximum performance. Don't forget to like, subscribe, and hit the bell!"

**Visual:**
- Subscribe reminder
- Next video preview

**Script:**
"Thanks for watching! See you in the final video!"

---

## Full Code Reference

**Script:**
"Here's the complete thread-safe implementation:"

**Visual:**
- Full code display

**Code:**
```cpp
#include <iostream>
#include <unordered_map>
#include <string>
#include <queue>
#include <vector>
#include <mutex>
#include <condition_variable>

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

int main() {
    Broker broker;

    Publisher pub(broker);
    Subscriber sub1(broker), sub2(broker);

    sub1.subscribe("A");
    sub2.subscribe("A");

    pub.publish("A", new Message("Hello, Topic A!"));

    broker.processMessages(); // Note: This will run indefinitely
}
```

---

## Production Notes

- **Duration:** ~23 minutes
- **Visuals needed:**
  - Race condition animations
  - Mutex lock/unlock visualizations
  - Code editor with syntax highlighting
  - Comparison diagrams (lock_guard vs unique_lock)
  - Thread timeline diagrams
  - Terminal output
- **Code:** Full implementation with detailed explanations
- **Tone:** Technical but accessible, solving real problems
- **Pacing:** Medium-slow - threading concepts need careful explanation
- **Key concepts:** Mutex, lock_guard, unique_lock, condition_variable, RAII

