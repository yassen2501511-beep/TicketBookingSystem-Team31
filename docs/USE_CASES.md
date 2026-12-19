# Use Case Scenarios — Ticket Booking System with Waiting List

These are three realistic situations in which the system would actually be used.
Each scenario covers: **who the users are**, **where and when it is used**, **the problem
without the system**, and **the step-by-step workflow and result**.

---

## Scenario 1 — MIU Music Club concert (university club ticketing desk)

**Users:** MIU students (customers) and the Music Club event coordinator (staff member
running the booking desk).

**Where and when:** Student Activities booth in the campus atrium, during the week before
the club's end-of-semester concert. The coordinator uses a laptop running the Ticket
Booking System; the data file `ticket_data.txt` keeps everything between sessions.

**The problem without the system:** The club signs students up on paper sheets and in a
group chat. Seats get counted twice or overbooked, and when a student cancels nobody
knows who was next in line. Sheets get lost between shifts, and students have no
booking reference to prove their seat.

**Step by step:**

1. The coordinator opens the application. Events, bookings and waiting lists saved from
   the previous session are loaded automatically from `ticket_data.txt`.
2. The coordinator adds the concert on the **Add Event** page: Event ID `EV1`, name
   `MIU Music Club Concert`, a future date (for example `2027-01-15`) and capacity `3`.
   The system checks that the date is a real date in `YYYY-MM-DD` format and is after
   today, then confirms the event was created.
3. The first three students book at the desk. Each enters a customer ID, full name and
   phone number. The phone number is validated; bookings `B1`, `B2` and `B3` are
   **Confirmed**. **Display Events** shows 3 confirmed, 0 remaining.
4. A fourth student, Mona, books. The event is full, so the system puts her on the
   **Waiting List** as `B4` at position 1. Karim books next and becomes `B5` at
   position 2. The **Waiting List** page shows the queue in order.
5. The next day Sara (`S1002`) cancels her confirmed booking. On the **Cancel Confirmed**
   page the coordinator selects the concert and enters Sara's customer ID. The system
   frees the ticket, takes the first waiting student (Mona, `B4`) and promotes her to
   **Confirmed** automatically, telling the coordinator that she was promoted. Karim
   moves up to position 1.
6. Karim later changes his mind and cancels his request on the **Cancel Waiting** page.
   He is removed from the queue without disturbing the others; his booking is kept in
   history as `Cancelled`.
7. The coordinator closes the application. Every action was already saved, so the next
   morning the same events, confirmed list and waiting queue are still there. Staff can
   use **Search Booking** to look up any booking by booking ID or customer ID in
   seconds, and **Confirmed Bookings** to print the final attendance list.

**Result:** The club never overbooks, the waiting list is strictly first-come
first-served, freed seats are offered to the next student immediately, and no paper
list can be lost.

---

## Scenario 2 — IEEE student branch hands-on AI workshop (lab registration)

**Users:** Student-branch volunteers (organizers) and engineering students registering
for a workshop.

**Where and when:** Registration desk in the computer lab during registration week, and
again at the lab door on workshop day.

**The problem without the system:** An online form keeps accepting responses even after
the lab's 2 available computers are taken. Volunteers keep a separate manual waitlist
and email students one by one when someone drops out. On workshop day there is no
single reliable list of who is confirmed.

**Step by step:**

1. The organizer opens the app and adds `EV2`, `IEEE Hands-on AI Workshop`, date
   `2027-02-20`, capacity `2`.
2. Youssef books and receives confirmed booking `B6`. Hana books and receives confirmed
   booking `B7`. The event now shows 2 confirmed, 0 remaining.
3. Nour books; because the workshop is full, the system adds her to the waiting list as
   `B8`, position 1. Two more students join as `B9` and `B10` (positions 2 and 3).
4. Youssef emails that he cannot attend. The organizer opens **Cancel Confirmed**,
   selects the workshop and enters Youssef's customer ID. The system cancels `B6`,
   frees the seat and immediately promotes Nour (`B8`) from the front of the queue to
   **Confirmed**. The organizer can now email Nour with her confirmed booking ID.
5. On workshop day the organizer opens **Confirmed Bookings**, selects the workshop and
   checks off the two confirmed students as they arrive. If a walk-in student asks
   whether they can still attend, the organizer checks the **Waiting List** page and
   tells them their exact position.

**Result:** The lab capacity is never exceeded, the waitlist order is automatic and
transparent, and the organizer has an up-to-date attendance list every day.

---

## Scenario 3 — Campus cinema screening night (box-office counter)

**Users:** Cinema front-desk staff (operators) and walk-in customers from the campus and
the neighbourhood.

**Where and when:** The small campus cinema box office on a Friday evening and the days
before the screening. Different staff members cover different shifts on the same
counter laptop.

**The problem without the system:** Staff draw the seat plan on paper and stick notes
for phone cancellations. At shift change the new staff member cannot tell which seats
are really sold or who called to cancel, so seats are double-sold and arguing with
customers takes time.

**Step by step:**

1. A staff member adds the screening `EV3`, `Career Fair 2027` (or a film night),
   capacity `50`, with a valid future date. Walk-in customers book and receive booking
   IDs such as `B8`.
2. When the screening sells out, new customers are added to the waiting list and are
   told their position. Cancelled bookings such as `B9` remain in the system with the
   status **Cancelled** for the record.
3. A customer calls to cancel. Any staff member uses **Cancel Confirmed** with the
   customer ID; the system cancels the booking and promotes the first waiting customer,
   showing the promoted booking ID. If a waiting customer cancels by phone, staff use
   **Cancel Waiting List Request**, which removes that request from the middle of the
   queue while keeping everyone else in the same order.
4. At shift change the next staff member opens the application and the full state is
   loaded from `ticket_data.txt`. **Search Booking** finds any customer's booking and
   its status in one step, so the staff can answer a customer's question immediately.

**Result:** All shifts see the same accurate ticket state, seats are never oversold,
the queue is fair, and customers get fast answers at the counter.
