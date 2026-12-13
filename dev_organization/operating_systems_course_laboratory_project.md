# Operating Systems Course - Laboratory Project
**Date:** 2026-04-27

## 1. Instructions
Please read the following instructions before starting the project.

* **Structure.** This project is worth 10 points out of the total grade of the course. As anticipated in the syllabus:
  * **20%** of the grade will be based on the code you write: correctness, adherence to the specifications, code quality, etc.
  * **10%** of the grade will be based on the report you write: clarity, completeness, presentation, etc.
  * **70%** of the grade will be based on the presentation you will give at the exam.

* **Submission.** You must submit an archive that:
  * is named `${surname1}_${surname2}_${surname3}.tar.gz` after the surnames of the group members. For example, if the surnames of the group members are Rossi, Bianchi and Verdi, the file must be named `Rossi_Bianchi_Verdi.tar.gz`. The order of the surnames does not matter.
  * contains a report, called `report.pdf`, which contains a description of your project, the design choices you made, and any other information you think is relevant. The report must be in PDF format and must be **no longer than 5 pages**.
  * contains a folder called `code`, which contains the source code of your project, organized as you wish. The code must be written in **C** and **Bash**, and it must compile and run correctly on the laboratory computers (or any Ubuntu 24.04 machine).

* **Compilation.** The project must include a way to compile the code and produce the necessary executables to run the project. You can choose to use either:
  * A `Makefile`, which compiles the code and produces the necessary executables to run the project. The Makefile must support at least the following targets:
    * `build`: compiles the project and produces the files required to run the project (check below for the required executables).
    * `clean`: removes all compiled files and executables, and restores the system to a clean state. It must also take care of cleaning up any IPC resources used by the project (e.g., named pipes).
    * `run`: executes one (possibly out of many) scenario of the project, at your choice, using the program(s) that the project requires (e.g., the bootstrapping program, the user script, etc.). *Tip:* you can choose to use the `ARGS` variable to allow passing arguments to the bootstrapping program when running it (`make run ARGS="--num-cooks=5"`).
  * A Bash script, called `build.sh`, that does exactly the same things stated above for the Makefile, but using Bash instead of Make. The script must support at least the following commands:
    * `./build.sh build`: compiles the code and produces the necessary executables to run the project.
    * `./build.sh clean`: removes any compiled files and executables, and restores the system to a clean state.
    * `./build.sh run`: executes a scenario of the project, at your choice, using the program(s) that the project requires.

* **Limitations.**
  * You can freely work on the project with your group and ask for help from the instructors or online, but you must write the code yourself. Plagiarism will be verified using software tools and will be punished according to the university regulations.
  * Any project not written in C and Bash (even $C++$, even if it compiles and runs correctly) will not be accepted.
  * You can use third-party libraries so long as they are included in your submission and they cause no issues with compilation and execution.
  * Solutions that deviate from the specifications will be penalized depending on the severity of the deviation.
  * If you are unsure about whether a certain design choice is acceptable, please ask the instructors (only after having read the specifications again).

* **Deadline.**
  * You (as a group) can choose to submit the project at any exam attempt of your choice: June, July, September (2026); January, or February (2027). Coordinating with your group members to choose the best time for you is your responsibility.
  * The attempt in which you submit the project will be the attempt in which you will attend the exam, as a group. If you submit the project in the June attempt, you will attend the exam in June, and so on.
  * In the Project submission page you can see on Moodle, you will see a deadline. That deadline is a hard deadline for the next exam attempt and is no later than five days before the exam date you see on Esse3. Late submissions will not be possible, as Moodle will automatically close the submission page at the deadline.
  * Once the attempt has passed, the instructors will re-open the submission page for the next attempt, and so on.
  * You can upload, delete and re-upload the project files as many times as you want. Once you are sure that your project is ready for submission, press the "Submit" button in Moodle to submit the project. That action will lock the submission page and make your submission final for that attempt.

---

## 2. Project 2026-3 - Fulfillment center

### 2.1 Setting
This project involves emulating an automated e-commerce fulfillment center (like an Amazon warehouse). The system is composed of multiple processes that cooperate to receive, process, and ship customer orders.

The core of the system is a **Warehouse process**: a heavily multi-threaded C program that manages an inventory of items and processes incoming orders using thread pools representing different roles (*Order Receivers*, *Picker Robots*, *Packers*). In addition, **Supplier processes** (also written in C) periodically deliver restocking shipments to the warehouse via IPC.

A bootstrapping Bash script sets up the environment (creates FIFOs, splits inventory if needed), and additional Bash scripts allow users to place orders, managers to control the system, and analysts to inspect log files.

### 2.2 Specification

#### 2.2.1 Item
An item is a simple data structure that contains the following fields:
* **Item ID:** an integer that uniquely identifies the item.
* **Description:** a string that describes the item.
* **Category:** a string that represents the item's category (e.g., `"Electronics"`, `"Books"`, `"Clothing"`).
* **Stock Level:** an integer that represents the current number of units available.

Feel free to use any data structure you like to represent an item in your code, as long as it contains the above fields. You can also add more fields if you want.

#### 2.2.2 Orders
An order is submitted by a client (via the `order.sh` Bash script) and contains the following information:
* **Client ID:** a string that identifies the client.
* **Item ID:** the integer ID of the requested item.
* **Quantity:** the number of units requested.

Each order progresses through the following stages:
1. **Received:** the order has been received by an Order Receiver thread.
2. **Picking:** a Picker Robot thread is retrieving the item from inventory.
3. **Packing:** a Packer thread is packaging the item.
4. **Shipped:** the order is complete and has been logged.

If the item is out of stock, the order is rejected immediately with an appropriate error code. If the item has insufficient stock, the order is partially filled (the available quantity is shipped, and the remainder is rejected).

#### 2.2.3 Inventory
The warehouse maintains an inventory of items loaded from an `inventory.csv` file at startup. The inventory is stored in shared memory within the warehouse process. Because multiple threads will read from and write to this inventory simultaneously (pickers decrementing stock, restocking from suppliers incrementing stock), you must protect it using appropriate synchronization primitives (e.g., Mutexes or Reader-Writer locks).

Once the system is running, the only modifications to inventory are:
* **Decrement** when a Picker fulfills an order.
* **Increment** when a Supplier delivers a restocking shipment.

#### 2.2.4 Thread pools
The warehouse process must spawn and manage the following thread pools:
* **Order Receivers (Producers):** A thread pool whose size is specified at startup. These threads listen for incoming order requests from external clients (via a named FIFO or Message Queue). When an order arrives, they validate it (check that the item exists and is in stock) and place it into the "Pending Orders Queue".
* **Picker Robots (Consumers/Producers):** A thread pool whose size is specified at startup. These threads constantly monitor the Pending Orders Queue. When an order is available, a picker takes it, finds the item in the Inventory, decrements the Stock Level, and moves the order to the "Packaging Queue". To simulate physical picking time, each picker must `sleep()` for a random duration (1–3 seconds) before completing.
* **Packers (Consumers):** A thread pool whose size is specified at startup. They take items from the Packaging Queue, simulate a packaging delay (`sleep()` for 1–3 seconds), and mark the order as "Shipped" by appending it to a log file (`orders.log`).

#### 2.2.5 Bounded buffers
The "Pending Orders Queue" and "Packaging Queue" are strictly bounded buffers (e.g., maximum 10 items at a time). You must implement these using appropriate blocking synchronization primitives (busy-waiting and spinlocks are not allowed).
* If the Pending Orders Queue is full, the Order Receiver must block (wait) until a Picker frees up space.
* If the Pending Orders Queue is empty, the Pickers must block (wait) without consuming CPU cycles (no busy-waiting/spinlocks allowed for this).
* The same rules apply to the Packaging Queue for Packers.

#### 2.2.6 Suppliers
Suppliers are separate C processes, forked by the main bootstrapping program. Each supplier periodically sends a restocking shipment to the warehouse via IPC (e.g., a named FIFO or message queue dedicated to supplier communication).

A restocking shipment contains:
* **Supplier ID:** an integer identifying the supplier.
* **Item ID:** the item being restocked.
* **Quantity:** the number of units delivered.

The warehouse must handle incoming restocking messages concurrently with order processing, safely locking the inventory to increment stock while pickers may be trying to decrement it.

Before starting the supplier processes, the bootstrapping script must generate configuration files for each supplier (e.g., `supplier_1.conf`, `supplier_2.conf`, etc.) that specify which items each supplier delivers, the quantity per shipment, and the delivery interval. The supplier processes read these configuration files at startup to know their delivery schedule and the items they supply.

The configuration file must follow this CSV format:
```csv
item_id, quantity_per_shipment, interval_seconds
```

For example:
```csv
item_id, quantity_per_shipment, interval_seconds
101,20,5
205,10,10
```

The algorithm for deriving the `supplier_N.conf` files from the initial `inventory.csv` is up to you, but it should ensure that all items are covered by at least one supplier, and that the delivery intervals are reasonable (e.g., between 5 and 15 seconds).

#### 2.2.7 Concurrency
* The warehouse must use multiple threads (as described above) for order processing. The choice of synchronization mechanism for protecting the inventory and the bounded buffers is up to you, but you must justify your choice in the report.
* Supplier processes run concurrently with the warehouse and communicate via IPC. The warehouse must handle supplier messages without blocking order processing.
* To allow for checking and assessing concurrency, pickers and packers must `sleep()` for a random duration (between 1 and 3 seconds) before completing each task, to simulate physical work.

#### 2.2.8 Management script
A Bash script must be written to manage the fulfillment center. The script must perform the following tasks:
* Check how many processes (warehouse + suppliers) are running (communicating via signals).
* Display the current inventory levels for all items.
* Display the current sizes of the Pending Orders and Packaging queues.
* Display order statistics by analyzing the log file (`orders.log`): total orders shipped, orders rejected, most popular items (use `grep`, `sort`, `awk`, `wc` as appropriate).
* Restock an item by sending a message to the warehouse via IPC.
* Gracefully shut down all processes (warehouse + suppliers) and clean up any IPC resources (FIFOs, shared memory, etc.).

The Bash script can use any method to communicate with the warehouse and supplier processes (e.g., signals, IPC, etc.) to retrieve the necessary information, e.g.:
* signals + writing to a temporary file
* sending a request via IPC and waiting for the response
* etc.

#### 2.2.9 Error handling
* All operations in the fulfillment center must use return codes to indicate the success or failure of the operation. The system must define a set of error codes that can be returned by the operations, such as `ITEM_NOT_FOUND`, `OUT_OF_STOCK`, `INVALID_QUANTITY`, `QUEUE_FULL`, etc. The error codes should be defined and used consistently by both C and Bash code, but do not need to be shared (e.g., you can `#define` the error code in C and use a variable in Bash, as long as they have the same value).
* Any parameter in any Bash and C function that can fail (e.g., due to invalid input, system errors, etc.) must handle the error gracefully.
* Any file operation (e.g., reading the inventory file, writing the order log, etc.) must check for errors and return appropriate errors if the operation fails (e.g., file not found).

#### 2.2.10 Edge cases
Check what happens when:
* Multiple clients order the last remaining units of the same item at the same time (race condition on inventory).
* A supplier restocks an item at the exact moment a picker is trying to decrement it.
* The Pending Orders Queue is full and multiple Order Receivers try to enqueue simultaneously.
* The Packaging Queue is empty and all Packers are waiting, then a single order arrives.
* A client orders an item that does not exist in the inventory.
* A client submits an order with quantity 0 or a negative number.
* The warehouse receives a `SIGTERM` while orders are in-flight (must complete or cleanly cancel pending orders before exiting).
* A supplier process crashes or is killed: the warehouse must not hang waiting for shipments.

### 2.3 Interfaces
For the sake of testing and grading, the following interfaces must be implemented:

* **Bootstrapping script**
  ```bash
  ./bootstrap.sh <num_receivers> <num_pickers> <num_packers> <queue_capacity> <num_suppliers> <inventory.csv>
  ```
  This script must: validate the inventory file, create any necessary FIFOs or IPC resources, generate supplier configuration files (`supplier_N.conf`), verify whether the executables are built, and start the warehouse and supplier processes.

* **Warehouse process**
  ```bash
  ./warehouse <num_receivers> <num_pickers> <num_packers> <queue_capacity> <inventory.csv>
  ```

* **Supplier process**
  ```bash
  ./supplier <supplier_id> <config_file>
  ```

* **Order script**
  ```bash
  ./order.sh <client_id> <item_id> <quantity>
  ```
  Example operations:
  * `./order.sh Alice 101 2` — Orders 2 units of item 101
  * `./order.sh Bob 205 1` — Orders 1 unit of item 205

  The script must wait for an IPC response from the warehouse indicating either success (with order details) or failure (with error code).

* **Management script**
  ```bash
  ./manage.sh <operation> [args...]
  ```
  Example operations:
  * `./manage.sh status` — Prints process status, queue sizes, and inventory summary
  * `./manage.sh restock 101 50` — Sends a restock command for 50 units of item 101
  * `./manage.sh report` — Analyzes `orders.log` and prints order statistics
  * `./manage.sh shutdown` — Gracefully shuts down all processes and cleans up IPC