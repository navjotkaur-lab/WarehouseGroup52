# Development notes

Important design choice: We are prioritazing modularity! (syncronization is decoupled from the main logic of the system)

1. For the queues in warehouse.c, we are using 2 semaphores (like the bounded buffer example we saw in class). However, it is not the only way to implement it. We could have also used mutexes and conditions variables.

2. For the access of the inventory, use the same solution that is used for the second readers-writers problem. However, all the concurrency logic is directly implemented by the inventory.c. Warning: AVOID adding an update to the inventory inside a critical session.

3. For the IPC between warehouse and supplier processes, we will use a message queue. We could have used a named pipe, however I thought a message queue worked better for structured messages. Message queues also offers extra functionality we don't need, however if this was a real system, using a message queue would allow us to introduce new functionalities more easily (like priority). The message queue allows us to send the entire message as a single thing, while with the named pipe we would need to deal with a byte stream. The pipes are usually faster, but I don't think the message queue would be that much slower given the amount of data we are tranfering.

4. Shutdown start when SIGTERM is received. The shutdown should be "graceful"

    - warehouse.c -> first stop the receiver, then packers and pickers only stop once queues are empty.

    We use an atomic variable for the bool running, which stop the receivers. Once we join all receiver, we send a stop message (a NULL order) for each picker thread. Then, the same for packers once we join all pickers. We need to do this otherwise the threads might get stuck in the semaphore.
    To stop the restock, once the main receives the SIGTERM, we send a stop message through the message queue (to solve the same problem as before, might get stuch waiting for restock). The stop message uses id = -1, so the supplier must be sure it doesn't have an id < 0.
    We chose to wait for SIGTERM in the main. Another option was to use a signal handler. However, sending a message through the message queue is not safe/recomended to do inside a signal handler. So, we choose the first option.

    - supplier.c -> very simple, there is only one thread, start shutdown when SIGTERM is received.

NOTE: restock id cannot be negative (remember to check)

5. Suppliers are not multithreaded. Easier to handle shutdown.

    How does restock works? A loop that checks the next deadline and delivers. (initial idea was creating a thread for each restock type)