# Development notes

1. For the queues in warehouse.c, we are using 2 semaphores (like the bounded buffer example we saw in class). However, it is not the only way to implement it. We could have also used mutexes and conditions variables.

2. For the access of the inventory, use the same solution that is used for the second readers-writers problem. However, all the concurrency logic is directly implemented by the inventory.c. Warning: AVOID adding an update to the inventory inside a critical session.