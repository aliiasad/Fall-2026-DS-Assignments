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

        // spec: LLL-DDDD -> 3 capital letters, a hyphen, 4 digits (length 8)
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

        // spec: slot i = (h1 + i * h2) mod m
        int probe(int home, int step, int i, int m) {
            return (int)(((long long)home + (long long)i * step) % m);
        }

        /* spec: h = 0, then for every char h = (h * 31 + ASCII(c)) mod m
        long long is used so the multiplication can never overflow*/
        int h1(const std::string& plate, int m) {
            long long h = 0;
            for (std::size_t i = 0; i < plate.size(); i++)  // size_t used since .size() returns unsigned long long
                h = (h * 31 + (int)plate[i]) % m;
            return (int)h;
        }

        /* spec: 1 + (sum of ASCII codes) mod (m - 1).. the "1 +" guarantees step
        is never 0 and since m is prime, any step in 1..m-1 is coprime to m, so
        the probe path visits EVERY slot before it repeats... that is the reason
        why the size has to stay prime.*/
        int h2(const std::string& plate, int m) {
            long long sum = 0;
            for (size_t i = 0; i < plate.size(); i++)   // size_t same reason as above
                sum += (int)plate[i];
            return 1 + (int)(sum % (m - 1));
        }

};
