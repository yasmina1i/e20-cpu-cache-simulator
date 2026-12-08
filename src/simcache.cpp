#include <cstddef>
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <limits>
#include <iomanip>
#include <regex>
#include <cstdlib>
#include <cstdint>

using namespace std;
// constants provided in project 1
size_t const static NUM_REGS = 8;
size_t const static MEM_SIZE = 1<<13;
size_t const static REG_SIZE = 1<<16;

// register list
uint16_t regs[8] = {0};

/*
    Prints out the correctly-formatted configuration of a cache.

    @param cache_name The name of the cache. "L1" or "L2"

    @param size The total size of the cache, measured in memory cells.
        Excludes metadata

    @param assoc The associativity of the cache. One of [1,2,4,8,16]

    @param blocksize The blocksize of the cache. One of [1,2,4,8,16,32,64])

    @param num_rows The number of rows in the given cache.
*/
void print_cache_config(const string &cache_name, int size, int assoc, int blocksize, int num_rows) {
    cout << "Cache " << cache_name << " has size " << size <<
        ", associativity " << assoc << ", blocksize " << blocksize <<
        ", rows " << num_rows << endl;
}

/*
    Prints out a correctly-formatted log entry.

    @param cache_name The name of the cache where the event
        occurred. "L1" or "L2"

    @param status The kind of cache event. "SW", "HIT", or
        "MISS"

    @param pc The program counter of the memory
        access instruction

    @param addr The memory address being accessed.

    @param row The cache row or set number where the data
        is stored.
*/
void print_log_entry(const string &cache_name, const string &status, int pc, int addr, int row) {
    cout << left << setw(8) << cache_name + " " + status <<  right <<
        " pc:" << setw(5) << pc <<
        "\taddr:" << setw(5) << addr <<
        "\trow:" << setw(4) << row << endl;
}



struct Row {
    vector<uint16_t> lru;   // LRU = lru[0], MRU = lru[last index]
    int assoc;              // associativity

    // Constructor to initialize the associativity
    Row(int a) : assoc(a) {}

    // if HIT, move tag to MRU and return true
    // else, return false
    bool parse_block(uint16_t tag) {
        for (size_t i = 0; i < lru.size(); i++) {
            if(lru[i] == tag) {
                // move tag to MRU
                lru.erase(lru.begin() + i);
                lru.push_back(tag);
                return true;
            }
        }
        return false;
    }
    
    // if direct-mapped cache, replaces the only block
    bool direct(uint16_t tag) {
        bool hit = (!lru.empty() && lru[0] == tag);
        lru.clear();
        lru.push_back(tag);
        return hit;
    }

    // if MISS, inserts new block (evicts LRU if full)
    void set(uint16_t tag) {
        // if row is full, evict LRU
        if (lru.size() >= (size_t)assoc) {
            lru.erase(lru.begin());
        }
        
        // inserts tag as MRU
        lru.push_back(tag);
    }

};

struct Cache {
    int size;
    int assoc;
    int blocksize;
    string name;
    int num_rows;
    vector<Row> rows;
    Cache(int s, int a, int b, string n) : size(s), assoc(a), blocksize(b), name(n) {
        num_rows = size / (assoc * blocksize);
        for (int i = 0; i < num_rows; ++i) {
            rows.emplace_back(assoc);
        }
    }

    // function that accesses the cache, prints log entry, and returns HIT or MISS
    string access(uint16_t addr, uint16_t pc) {
        // calculates block_id, row, and tag when memory is accessed
        uint16_t block_id = addr / blocksize;
        uint16_t row = block_id % num_rows;
        uint16_t tag = block_id / num_rows;
        string stat;
        // if associativity is 1, then it's a direct-mapped cache
        // status is a HIT if the tag exists, MISS otherwise
        if (assoc == 1) {
            stat = rows[row].direct(tag) ? "HIT" : "MISS";
        } 
        else if (!rows[row].parse_block(tag)) {
            // moves tag to MRU (evicts LRU if needed)
            stat = "MISS";
            rows[row].set(tag);
        } 
        else {
            // tag already moved to MRU when we ran parse_block in else if
            stat = "HIT";
        }
        print_log_entry(name, stat, pc, addr, row);
        return stat; // HIT or MISS
    }

    // function that writes to cache and prints log entry
    void write(uint16_t addr, uint16_t pc) {
        // calculates block_id, row, and tag when memory is accessed
        uint16_t block_id = addr / blocksize;
        uint16_t row = block_id % num_rows;
        uint16_t tag = block_id / num_rows;

        // if associativity is 1, then it's a direct-mapped cache
        // just replace the one tag
        if (assoc == 1) {
            rows[row].direct(tag); // returns hit/miss
        }
        // associative: write-allocate with LRU
        // if the HIT, parse_block will move tag to MRU 
        // if MISS, we move tag to MRU and evict LRU
        else if (!rows[row].parse_block(tag)){
            rows[row].set(tag);
        }
        // on HIT, no evictions needed

        print_log_entry(name, "SW", pc, addr, row);
    }

    // updates tag and lru for L2 if L1 is a hit
    void insert(uint16_t addr, uint16_t pc) {
        // calculates block_id, row, and tag when memory is accessed
        uint16_t block_id = addr / blocksize;
        uint16_t row = block_id % num_rows;
        uint16_t tag = block_id / num_rows;
        // if associativity is 1, then it's a direct-mapped cache
        if (assoc == 1) {
            rows[row].direct(tag);
        }
        // only allocate tag if it's a MISS
        else if (!rows[row].parse_block(tag)) {
            rows[row].set(tag);
        }
    }

};

// given in project 1: loads an E20 machine code file
void load_machine_code(ifstream &f, uint16_t mem[]) {
    regex machine_code_re("^ram\\[(\\d+)\\] = 16'b(\\d+);.*$");
    size_t expectedaddr = 0;
    string line;
    while (getline(f, line)) {
        smatch sm;
        if (!regex_match(line, sm, machine_code_re)) {
            cerr << "Can't parse line: " << line << endl;
            exit(1);
        }
        size_t addr = stoi(sm[1], nullptr, 10);
        unsigned instr = stoi(sm[2], nullptr, 2);
        if (addr != expectedaddr) {
            cerr << "Memory addresses encountered out of sequence: " << addr << endl;
            exit(1);
        }
        if (addr >= MEM_SIZE) {
            cerr << "Program too big for memory" << endl;
            exit(1);
        }
        expectedaddr ++;
        mem[addr] = instr;
    }
}

// helper function for sign extensions
uint16_t sign_extend7(int instr) {
    uint16_t imm = instr & 127;
    if (imm & 64) {
        imm |= ~127;
    }
    return imm;
}

// my E20 simulator from project 1, edited to run with cache lines 
void simulate(uint16_t pc, uint16_t mem[], Cache* L1, Cache* L2 = nullptr) {
    while((mem[pc & 8191] - (2 << 13) != (pc & 8191)) && (mem[pc & 8191] != 0)) {
        int instr = mem[pc & 8191];
        int opcode = (instr >> 13) & 7;
        if (opcode == 0) { // for add, sub, or, and, slt, jr
            int imm = instr & 15;
            int regA = (instr >> 10) & 7;
            if (imm == 8) { // jr
                pc = regs[regA]; // jumps to the memory address in regA
            }
            else {
                int regB = (instr >> 7) & 7;
                int regDst = (instr >> 4) & 7;
                if (imm == 0) { // add
                    regs[regDst] = regs[regA] + regs[regB];
                }
                else if (imm == 1) { // sub
                    regs[regDst] = (regs[regA] - regs[regB]) & 65535;
                }
                else if (imm == 2) { // or
                    regs[regDst] = regs[regA] | regs[regB];
                }
                else if (imm == 3) { // and
                    regs[regDst] = regs[regA] & regs[regB];
                }
                else if (imm == 4) { // slt
                    regs[regDst] = ((int16_t)regs[regA] < (int16_t)regs[regB]) ? 1 : 0;
                }
                ++pc;
            }
        }
        else if (opcode == 7) { // slti
            uint16_t imm = sign_extend7(instr);
            int regSrc = (instr >> 10) & 7;
            int regDst = (instr >> 7) & 7;
            regs[regDst] = ((int16_t)regs[regSrc] < (int16_t)imm) ? 1 : 0;
            ++pc;
        }
        // CHANGE TO LW: accesses cache memory
        // if the L1 status is a MISS and L2 exists,
        // then the memory of L2 is also accessed
        else if (opcode == 4) { // lw
            int regAddr = (instr >> 10) & 7;
            int regDst = (instr >> 7) & 7;
            uint16_t offset = sign_extend7(instr);
            uint16_t addr = (uint16_t)(regs[regAddr] + offset);
            string L1_status = L1->access(addr,pc);
            if (L1_status == "MISS" && L2) {
                string L2_status = L2->access(addr, pc);
                // updates tags/LRU if L2 is a HIT
                if (L2_status == "HIT") {
                    L1->insert(addr, pc);
                }
            }
            regs[regDst] = mem[addr & 8191];
            ++pc;
        }
        // CHANGE TO SW: write to L1 (and L2 if it exists)
        // using the address and the pc value
        else if (opcode == 5) { // sw
            int regAddr = (instr >> 10) & 7;
            int regSrc = (instr >> 7) & 7;
            uint16_t offset = sign_extend7(instr);
            uint16_t addr = (uint16_t)(regs[regAddr] + offset);
            mem[addr & 8191] = regs[regSrc];

            L1->write(addr, pc);
            if (L2) {
                L2->write(addr,pc);
            }

            ++pc;
        }
        else if (opcode == 6) { // jeq
            int regA = (instr >> 10) & 7;
            int regB = (instr >> 7) & 7;
            uint16_t offset = sign_extend7(instr);
            if (regs[regA] == regs[regB]) {
                pc = (uint16_t)(pc + 1 + offset);
            } else {
                pc = (uint16_t)(pc + 1);
            }
        }
        else if (opcode == 1) { // addi
            int regSrc = (instr >> 10) & 7;
            int regDst = (instr >> 7) & 7;
            uint16_t imm = sign_extend7(instr);
            
            regs[regDst] = (uint16_t)(regs[regSrc] + imm);
            ++pc;
        }
        else if (opcode == 2) { // j
            uint16_t target = (uint16_t)(instr & 8191);
            pc = target;
        }
        else if (opcode == 3) { // jal
            int imm = instr - (opcode << 13);
            regs[7] = pc + 1;
            pc = imm;
        }
        else {
            ++pc;
        }
        regs[0] = 0;
    }
}

/**
    Main function
    Takes command-line args as documented below
*/
int main(int argc, char *argv[]) {
    /*
        Parse the command-line arguments
    */
    char *filename = nullptr;
    bool do_help = false;
    bool arg_error = false;
    string cache_config;
    for (int i=1; i<argc; i++) {
        string arg(argv[i]);
        if (arg.rfind("-",0)==0) {
            if (arg== "-h" || arg == "--help")
                do_help = true;
            else if (arg=="--cache") {
                i++;
                if (i>=argc)
                    arg_error = true;
                else
                    cache_config = argv[i];
            }
            else
                arg_error = true;
        } else {
            if (filename == nullptr)
                filename = argv[i];
            else
                arg_error = true;
        }
    }
    /* Display error message if appropriate */
    if (arg_error || do_help || filename == nullptr) {
        cerr << "usage " << argv[0] << " [-h] [--cache CACHE] filename" << endl << endl;
        cerr << "Simulate E20 cache" << endl << endl;
        cerr << "positional arguments:" << endl;
        cerr << "  filename    The file containing machine code, typically with .bin suffix" << endl<<endl;
        cerr << "optional arguments:"<<endl;
        cerr << "  -h, --help  show this help message and exit"<<endl;
        cerr << "  --cache CACHE  Cache configuration: size,associativity,blocksize (for one"<<endl;
        cerr << "                 cache) or"<<endl;
        cerr << "                 size,associativity,blocksize,size,associativity,blocksize"<<endl;
        cerr << "                 (for two caches)"<<endl;
        return 1;
    }

    /* parse cache config */
    if (cache_config.size() > 0) {
        vector<int> parts;
        size_t pos;
        size_t lastpos = 0;
        while ((pos = cache_config.find(",", lastpos)) != string::npos) {
            parts.push_back(stoi(cache_config.substr(lastpos,pos)));
            lastpos = pos + 1;
        }
        parts.push_back(stoi(cache_config.substr(lastpos)));

        // opening file
        ifstream f(filename);
        if (!f.is_open()) {
            cerr << "Can't open file "<<filename<<endl;
            return 1;
        } 

        uint16_t mem[8192] = {0};
        // loading machine code
        load_machine_code(f, mem);
        uint16_t pc = 0;


        // initializing caches to nullptrs
        Cache* L1 = nullptr;
        Cache* L2 = nullptr;

        if (parts.size() == 3) {
            int L1size = parts[0];
            int L1assoc = parts[1];
            int L1blocksize = parts[2];
            // TODO: execute E20 program and simulate one cache here
            
            // creating L1 cache
            L1 = new Cache(L1size, L1assoc, L1blocksize, "L1");
            // print cache config for L1 cache
            print_cache_config("L1", L1size, L1assoc, L1blocksize, L1size / (L1assoc * L1blocksize));
            // simulates L1 starting at pc = 0
            simulate(pc, mem, L1);

        } else if (parts.size() == 6) {
            int L1size = parts[0];
            int L1assoc = parts[1];
            int L1blocksize = parts[2];
            int L2size = parts[3];
            int L2assoc = parts[4];
            int L2blocksize = parts[5];
            // TODO: execute E20 program and simulate two caches here

            // creating L1 & L2 caches
            L1 = new Cache(L1size, L1assoc, L1blocksize, "L1");
            L2 = new Cache(L2size, L2assoc, L2blocksize, "L2");

            // print cache config for both caches
            print_cache_config("L1", L1size, L1assoc, L1blocksize, L1size / (L1assoc * L1blocksize));
            print_cache_config("L2", L2size, L2assoc, L2blocksize, L2size / (L2assoc * L2blocksize));

            // simulates L1 & L2 starting at pc = 0
            simulate(pc, mem, L1, L2);
            
        } else {
            cerr << "Invalid cache config"  << endl;
            return 1;
        }
    }

    return 0;
}
//ra0Eequ6ucie6Jei0koh6phishohm9
