// File: StepQueue.h - Defines the StepQueue class for managing recipe steps using a singly-linked list.

#pragma once
#include <string>
#include <stdexcept>

// Singly-linked list node for recipe steps
struct StepNode
{
    std::string description; // Description of the step
    StepNode *next;          // Pointer to the next step in the list
    StepNode(const std::string &inputtedDescription)
        : description(inputtedDescription), next(nullptr) {}
};

class StepQueue
{
private:
    StepNode *head_; // Pointer to the front of the queue
    StepNode *tail_; // Pointer to the rear of the queue
    int count_;      // Number of steps in the queue
public:
    // Constructor and Destructor
    StepQueue() : head_(nullptr), tail_(nullptr), count_(0) {}
    ~StepQueue() { Clear(); }

    // Copy constructor - creates a new queue that is a deep copy of the original queue
    StepQueue(const StepQueue &original) : head_(nullptr), tail_(nullptr), count_(0)
    {
        StepNode *current = original.head_;
        while (current)
        {
            Enqueue(current->description);
            current = current->next;
        }
    }
    // Assignment operator - assigns one queue to another, ensuring a deep copy
    // Used when an existing StepQueue is assigned the value of another StepQueue
    StepQueue &operator=(const StepQueue &original)
    {
        if (this != &original)
        {
            Clear();
            StepNode *current = original.head_;
            while (current)
            {
                Enqueue(current->description);
                current = current->next;
            }
        }
        return *this;
    }

    // Check if the queue is empty
    bool IsEmpty() const
    {
        return count_ == 0;
    }
    // Get the current number of steps in the queue
    int Size() const
    {
        return count_;
    }
    //Accessor to allow read-only traversal of the queue
    StepNode* GetHead() const {return head_;}

    // Add a new step to the end of the queue
    void Enqueue(const std::string &description)
    {
        StepNode *newNode = new StepNode(description);
        if (IsEmpty())
        {
            head_ = tail_ = newNode;
        }
        else
        {
            tail_->next = newNode;
            tail_ = newNode;
        }
        count_++;
    }

    // Remove and return the step at the front of the queue
    std::string Dequeue()
    {
        if (IsEmpty())
        {
            throw std::runtime_error("StepQueue is empty. Cannot dequeue.");
        }
        StepNode *temp = head_;
        std::string stepDescription = head_->description;
        head_ = head_->next;
        delete temp;
        count_--;
        if (IsEmpty())
        {
            tail_ = nullptr;
        }
        return stepDescription;
    }

    // Clear the entire queue, freeing memory
    void Clear()
    {
        while (head_)
        {
            StepNode *temp = head_;
            head_ = head_->next;
            delete temp;
        }
        tail_ = nullptr;
        count_ = 0;
    }
};
