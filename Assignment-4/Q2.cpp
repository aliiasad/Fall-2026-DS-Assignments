#include <iostream>
#include <iomanip>
#include <string>


/* Q2 --> Motorway toll permits (open addressing + double hashing)

Spec relation in one place (so the code below is easy to map to the pdf):
Part A  -> registerPermit() + printTable()   (validation order, duplicate scan)
Part B  -> lookup(), cancelPermit(), renew() (search skips DELETED, stops at EMPTY)
Part C  -> lazy expiry, done INSIDE scanPath() so every operation gets it for free
Part D  -> rehash() + the 60% rule inside registerPermit()
Part E  -> stats()

Only std::string (for the plate) and he table is a raw array of Permit */

class PermitRegistry {
    private:
        // "Every slot of the table is EMPTY, FULL or DELETED"
        // plain int constants are used for the three states
        static const int EMPTY = 0;
        static const int FULL = 1;
        static const int DELETED = 2;

        /* a slot of the table IS a permit record, it carries its own state.
        The record is scenario specific (plate, owner, valid-until) and not a
        generic key/value, as asked in the implementation instructions.*/
        class Permit {
            public:
                std::string plate;
                int ownerId;
                int validUntil;
                int state;      // one of EMPTY / FULL / DELETED

                // def. and para constructors for permit
                Permit() : plate(""), ownerId(0), validUntil(0), state(EMPTY) {}

                Permit(const std::string& p, int owner, int until)
                    : plate(p), ownerId(owner), validUntil(until), state(FULL) {}

                // spec: valid-until <= current time means expired
                bool isExpired(int now) const {
                    return validUntil <= now;
                }

                // prints one slot exactly like the sample output of printTable()
                void print(int index) const {
                    std::cout << "[" << std::setw(2) << index << "] ";
                    if (state == EMPTY)
                        std::cout << "EMPTY";
                    else if (state == DELETED)
                        std::cout << "DELETED";
                    else
                        std::cout << "FULL " << plate << " owner=" << ownerId
                        << " until=" << validUntil;
                    std::cout << std::endl;
                }
        };

        Permit* table;   // the raw hash table
        int size;        // current table size (always a prime)

        public:

        // (private helpers, they touch private data so they live inside the class)
        // bool isValidPlate(const std::string& plate);
        // int h1(const std::string& plate, int m);
        // int h2(const std::string& plate, int m);
        // int probe(int home, int step, int i, int m);
        // int scanPath(const std::string& plate, int now, int& examined, int& firstDeleted, int& emptySlot);
        // int usedSlots();
        // void rehash(int now);
        // bool isPrime(int x);
        // int nextPrime(int x);
        // keep the prototypes commented out.. cpp doesnt allow prototypes in classes
        // if the actual func is also implemented inside class


        // table size starts at 11 in the spec
        PermitRegistry(int startSize = 11) : table(nullptr), size(0) {
            /* spec says the size must always be prime, so if some other number
            comes in, we simply move to the smallest prime that is >= it*/
            size = nextPrime(startSize - 1);
            table = new Permit[size];
        }

        private:

        bool isPrime(int x) {
            if (x < 2)
                return false;
            for (int d = 2; d * d <= x; d++)
                if (x % d == 0)
                    return false;
            return true;
        }

        // smallest prime strictly greater than x
        int nextPrime(int x) {
            int candidate = x + 1;
            while (!isPrime(candidate))
                candidate++;
            return candidate;
        }

        // spec --> LLL-DDDD -> 3 capital letters, a hyphen, 4 digits (length 8)
        bool isValidPlate(const std::string& plate) {
            if (plate.size() != 8)
                return false;
            for (int i = 0; i < 3; i++)
                if (plate[i] < 'A' || plate[i] > 'Z')
                    return false;
            if (plate[3] != '-')
                return false;
            for (int i = 4; i < 8; i++)
                if (plate[i] < '0' || plate[i] > '9')
                    return false;
            return true;
        }

        // spec --> slot i = (h1 + i * h2) mod m
        int probe(int home, int step, int i, int m) {
            return (int)(((long long)home + (long long)i * step) % m);
        }

        /* spec --> h = 0, then for every char h = (h * 31 + ASCII(c)) mod m
        long long is used so the multiplication can never overflow*/
        int h1(const std::string& plate, int m) {
            long long h = 0;
            for (std::size_t i = 0; i < plate.size(); i++)  // size_t used since .size() returns unsigned long long
                h = (h * 31 + (int)plate[i]) % m;
            return (int)h;
        }

        /* spec --> 1 + (sum of ASCII codes) mod (m - 1).. the "1 +" guarantees step
        is never 0 and since m is prime, any step in 1..m-1 is coprime to m, so
        the probe path visits EVERY slot before it repeats... that is the reason
        why the size has to stay prime.*/
        int h2(const std::string& plate, int m) {
            long long sum = 0;
            for (size_t i = 0; i < plate.size(); i++)   // size_t same reason as above
                sum += (int)plate[i];
            return 1 + (int)(sum % (m - 1));
        }

        /*design note --> rehash builds a brand new array of the new prime size and
        walks the OLD array from slot 0 to size-1 (spec: "in the order of the old
        slots")... only FULL and not-expired permits are moved. DELETED and expired
        ones are dropped silently (no Expired line). While moving, every permit
        simply takes the first EMPTY slot of its path in the new table because
        the new table has no DELETED slots and no duplicates can exist.*/
        void rehash(int now) {
            int newSize = nextPrime(2 * size);
            Permit* newTable = new Permit[newSize];
            int moved = 0;

            for (int i = 0; i < size; i++) {
                if (table[i].state != FULL || table[i].isExpired(now))
                    continue;

                int home = h1(table[i].plate, newSize);
                int step = h2(table[i].plate, newSize);
                for (int k = 0; k < newSize; k++) {
                    int slot = probe(home, step, k, newSize);
                    if (newTable[slot].state == EMPTY) {
                        newTable[slot] = table[i];
                        moved++;
                        break;
                    }
                }
            }

            std::cout << "Rehash: size " << size << " -> " << newSize << ", "
            << moved << " permits moved." << std::endl;

            delete[] table;
            table = newTable;
            size = newSize;
        }

        // used = FULL + DELETED (spec of Part D)
        int usedSlots() {
            int used = 0;
            for (int i = 0; i < size; i++)
                if (table[i].state != EMPTY)
                    used++;
            return used;
        }

        /*design note: ONE function walks the probe path for every operation, so
        the lazy expiry of Part C is written only once.. what it does:
          -->stops at the first EMPTY slot (examined counts that slot too)
          -->a FULL slot whose permit is expired turns DELETED right now, prints
            the Expired line, and the walk carries on as if it was always DELETED
          -->DELETED slots never stop the walk, but the first one is remembered
            in firstDeleted (register wants to reuse it)
          --->returns the slot of the plate if found, else -1
        at most m probes are made so that a completely full table cannot loop*/
        int scanPath(const std::string& plate, int now, int& examined,
        int& firstDeleted, int& emptySlot) {
            int home = h1(plate, size);
            int step = h2(plate, size);

            examined = 0;
            firstDeleted = -1;
            emptySlot = -1;

            for (int i = 0; i < size; i++) {
                int slot = probe(home, step, i, size);
                examined++;

                if (table[slot].state == EMPTY) {
                    emptySlot = slot;
                    return -1;
                }

                // lazy expiry (Part C) - only FULL slots can be expired
                if (table[slot].state == FULL && table[slot].isExpired(now)) {
                    table[slot].state = DELETED;
                    std::cout << "Expired: " << table[slot].plate << " at slot "
                    << slot << " marked deleted." << std::endl;
                }

                if (table[slot].state == DELETED) {
                    if (firstDeleted == -1)
                        firstDeleted = slot;
                    continue;
                }

                // FULL and alive, so compare the plate
                if (table[slot].plate == plate)
                    return slot;
            }
            return -1;
        }
};
