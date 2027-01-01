# Development notes

Important design choice: We are prioritazing modularity! (syncronization is decoupled from the main logic of the system)

1. For the queues in warehouse.c, we are using 2 semaphores (like the bounded buffer example we saw in class). However, it is not the only way to implement it. We could have also used mutexes and conditions variables.

2. For the access of the inventory, use the same solution that is used for the second readers-writers problem. However, all the concurrency logic is directly implemented by the inventory.c. Warning: AVOID adding an update to the inventory inside a critical session.

3. For the IPC between warehouse and supplier processes, we will use a message queue. We could have used a named pipe, however I thought a message queue worked better for structured messages. Message queues also offers extra functionality we don't need, however if this was a real system, using a message queue would allow us to introduce new functionalities more easily (like priority). The message queue allows us to send the entire message as a single thing, while with the named pipe we would need to deal with a byte stream. The pipes are usually faster, but I don't think the message queue would be that much slower given the amount of data we are tranfering.

4. Shutdown start when SIGTERM is received. The shutdown should be "graceful"

    - warehouse.c -> first stop the receiver, then packers and pickers only stop once queues are empty.

NOTE: restock id cannot be negative (remember to check)