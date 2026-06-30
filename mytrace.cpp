#include "pin.H"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <cxxabi.h>
#include <iomanip>

using namespace std;

typedef unsigned long long MemoryAddress;

// CONFIGURATION AND UTILS
struct CacheConfig { string name; int sets; int associativity; int blockSize; string policy; };
CacheConfig l1Config = {"L1", 128, 4, 64, "LRU"};
CacheConfig l2Config = {"L2", 512, 8, 64, "LRU"};
CacheConfig compConfig = {"L1_Comp", 128, 4, 64, "COMP"}; 

int getLog2(int n) { int bits = 0; while (n >>= 1) ++bits; return bits; }

// CACHE HARDWARE SIMULATION
class CacheBlock {
public:
    MemoryAddress tag; bool valid; unsigned int lastUsedTimestamp;
    CacheBlock() : tag(0), valid(false), lastUsedTimestamp(0) {}
};

class CacheSet {
public:
    vector<CacheBlock> blocks; vector<int> exactOrder;
    unsigned int globalTimer; int fifoPtr; int assoc;

    CacheSet(int associativity) : globalTimer(0), fifoPtr(0), assoc(associativity) {
        blocks.resize(assoc); exactOrder.resize(assoc);
        for (int i = 0; i < assoc; ++i) exactOrder[i] = i;
    }

    bool checkHit(MemoryAddress tag) {
        for (int i = 0; i < assoc; ++i) if (blocks[i].valid && blocks[i].tag == tag) return true;
        return false;
    }

    void update(MemoryAddress tag, const string& policy) {
        if (policy == "LRU" || policy == "EXACT") {
            int hitIndex = -1;
            for (int i = 0; i < assoc; ++i) if (blocks[i].valid && blocks[i].tag == tag) { hitIndex = i; break; }
            if (hitIndex != -1) updateOrder(hitIndex);
        } else if (policy == "APPROX") {
            globalTimer++;
            for (int i = 0; i < assoc; ++i) if (blocks[i].valid && blocks[i].tag == tag) { blocks[i].lastUsedTimestamp = globalTimer; break; }
        }
    }

    void insert(MemoryAddress tag, const string& policy) {
        int victim = -1;
        for (int i = 0; i < assoc; ++i) if (!blocks[i].valid) { victim = i; break; }

        if (victim == -1) {
            if (policy == "LRU" || policy == "EXACT") victim = exactOrder[assoc - 1];
            else if (policy == "APPROX") {
                globalTimer++; victim = 0; unsigned int oldest = blocks[0].lastUsedTimestamp;
                for (int i = 1; i < assoc; ++i) if (blocks[i].lastUsedTimestamp < oldest) { oldest = blocks[i].lastUsedTimestamp; victim = i; }
            } 
            else if (policy == "FIFO") { victim = fifoPtr; fifoPtr = (fifoPtr + 1) % assoc; }
            else if (policy == "RANDOM") victim = rand() % assoc;
        }

        blocks[victim].valid = true; blocks[victim].tag = tag;
        if (policy == "LRU" || policy == "EXACT") updateOrder(victim);
        else if (policy == "APPROX") blocks[victim].lastUsedTimestamp = globalTimer;
    }

private:
    void updateOrder(int wayIndex) {
        int pos = -1;
        for (int i = 0; i < assoc; ++i) if (exactOrder[i] == wayIndex) { pos = i; break; }
        for (int i = pos; i > 0; --i) exactOrder[i] = exactOrder[i - 1];
        exactOrder[0] = wayIndex;
    }
};

class Cache {
public:
    int numSets, associativity, blockSizeBits, setsBits; string policy;
    vector<CacheSet> sets;

    Cache(CacheConfig cfg) {
        numSets = cfg.sets; associativity = cfg.associativity;
        blockSizeBits = getLog2(cfg.blockSize); setsBits = getLog2(numSets); policy = cfg.policy;
        for (int i = 0; i < numSets; ++i) sets.push_back(CacheSet(associativity));
    }

    bool checkHit(MemoryAddress addr) {
        MemoryAddress setIndex = (addr >> blockSizeBits) & (numSets - 1);
        return sets[setIndex].checkHit(addr >> (blockSizeBits + setsBits));
    }

    void update(MemoryAddress addr) {
        MemoryAddress setIndex = (addr >> blockSizeBits) & (numSets - 1);
        sets[setIndex].update(addr >> (blockSizeBits + setsBits), policy);
    }

    void insert(MemoryAddress addr) {
        MemoryAddress setIndex = (addr >> blockSizeBits) & (numSets - 1);
        sets[setIndex].insert(addr >> (blockSizeBits + setsBits), policy);
    }

    bool accessForSim(MemoryAddress addr) {
        if (checkHit(addr)) { update(addr); return true; } 
        else { insert(addr); return false; }
    }
};

Cache *l1Cache, *l2Cache, *compExactCache, *compApproxCache, *compFifoCache, *compRandomCache;

// STATISTICS AND CONTEXT TRACKING
#define LOC_WINDOW 8

class FunctionStats {
public:
    string name;
    long long instructions, memoryAccesses, l1Hits, l1Misses, l2Hits, l2Misses;
    long long exactMisses, approxMisses, fifoMisses, randomMisses;
    MemoryAddress accessHistory[LOC_WINDOW];
    int historyIdx; long long spatialHits, temporalHits;

    FunctionStats(string n) : name(n), instructions(0), memoryAccesses(0), l1Hits(0), l1Misses(0), l2Hits(0), l2Misses(0),
          exactMisses(0), approxMisses(0), fifoMisses(0), randomMisses(0), historyIdx(0), spatialHits(0), temporalHits(0) {
              for(int i=0; i<LOC_WINDOW; i++) accessHistory[i] = 0;
          }

    void recordLocality(MemoryAddress blockAddr) {
        bool sHit = false, tHit = false;
        for (int i = 0; i < LOC_WINDOW; i++) {
            if (accessHistory[i] == 0) continue;
            if (accessHistory[i] == blockAddr) tHit = true;
            long long diff = (long long)accessHistory[i] - (long long)blockAddr;
            if (diff >= -2 && diff <= 2 && diff != 0) sHit = true;
        }
        if (sHit) spatialHits++;
        if (tHit) temporalHits++;
        accessHistory[historyIdx] = blockAddr; historyIdx = (historyIdx + 1) % LOC_WINDOW;
    }
    
    string getBestPolicy() {
        if (exactMisses <= approxMisses && exactMisses <= fifoMisses && exactMisses <= randomMisses) return "LRU";
        if (approxMisses <= exactMisses && approxMisses <= fifoMisses && approxMisses <= randomMisses) return "ApproxLRU";
        if (fifoMisses <= exactMisses && fifoMisses <= approxMisses && fifoMisses <= randomMisses) return "FIFO";
        return "Random";
    }
};

map<string, FunctionStats*> functionMap;
vector<FunctionStats*> callStack;
FunctionStats* activeContext = nullptr;

// Tracking calls injected into binary
VOID RoutineEntry(FunctionStats* stats) {
    cout << "ENTER " << stats->name << "\n";
    callStack.push_back(activeContext);
    activeContext = stats;
}

VOID RoutineExit(FunctionStats* stats) {
    cout << "EXIT " << stats->name << "\n";
    if (!callStack.empty()) { 
        activeContext = callStack.back(); 
        callStack.pop_back(); 
    } else {
        activeContext = nullptr;
    }
}

VOID CountInstructions() {
    if (activeContext) activeContext->instructions++;
}

VOID RecordMemoryAccess(ADDRINT addr) {
    if (!activeContext) return;
    MemoryAddress address = (MemoryAddress)addr;
    activeContext->memoryAccesses++;
    activeContext->recordLocality(address >> l1Cache->blockSizeBits);

    if (l1Cache->checkHit(address)) { l1Cache->update(address); activeContext->l1Hits++; } 
    else {
        activeContext->l1Misses++;
        if (l2Cache->checkHit(address)) { l2Cache->update(address); activeContext->l2Hits++; l1Cache->insert(address); } 
        else { activeContext->l2Misses++; l2Cache->insert(address); l1Cache->insert(address); }
    }

    if (!compExactCache->accessForSim(address)) activeContext->exactMisses++;
    if (!compApproxCache->accessForSim(address)) activeContext->approxMisses++;
    if (!compFifoCache->accessForSim(address)) activeContext->fifoMisses++;
    if (!compRandomCache->accessForSim(address)) activeContext->randomMisses++;
}
// PIN INSTRUMENTATION LOGIC
VOID InstrumentRoutine(RTN rtn, VOID* v) {
    if (!RTN_Valid(rtn)) return;
    SEC sec = RTN_Sec(rtn);
    IMG img = SEC_Img(sec);
    if (!IMG_Valid(img) || !IMG_IsMainExecutable(img)) return;

    string rawName = RTN_Name(rtn);
    int status; 
    char* demangled = abi::__cxa_demangle(rawName.c_str(), 0, 0, &status);
    string funcName = (status == 0) ? string(demangled) : rawName; 
    if (demangled) free(demangled);

    // 1. STRIP PARAMETERS to prevent vector<int> from triggering the std:: filter
    string cleanName = funcName;
    size_t parenPos = cleanName.find('(');
    if (parenPos != string::npos) {
        cleanName = cleanName.substr(0, parenPos);
    }

    // 2. STRICT FILTERING (Using cleanName)
    if (cleanName.find("std::") != string::npos) return;
    if (cleanName.find("_ZSt") == 0) return; // Un-demangled STL
    if (cleanName.find(".plt") != string::npos || cleanName.find("@plt") != string::npos) return;
    if (cleanName.find("operator new") != string::npos || cleanName.find("operator delete") != string::npos) return;
    if (cleanName.find("__") == 0) return; // Compiler internals (__libc_csu_init, etc.)
    if (cleanName == "main" || cleanName == "_start" || cleanName == "_init" || cleanName == "_fini" || cleanName == "frame_dummy") return;
    if (cleanName == "register_tm_clones" || cleanName == "deregister_tm_clones") return;

    // Use cleanName for the report so it looks professional in the CSV
    if (functionMap.find(cleanName) == functionMap.end()) {
        functionMap[cleanName] = new FunctionStats(cleanName);
    }
    FunctionStats* stats = functionMap[cleanName];

    RTN_Open(rtn);
    
    // Inject ENTER hook
    RTN_InsertCall(rtn, IPOINT_BEFORE, (AFUNPTR)RoutineEntry, IARG_PTR, stats, IARG_END);
    
    // Inject EXIT hook dynamically via RET instructions
    for (INS ins = RTN_InsHead(rtn); INS_Valid(ins); ins = INS_Next(ins)) {
        if (INS_IsRet(ins)) {
            INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)RoutineExit, IARG_PTR, stats, IARG_END);
        }
    }
    
    RTN_Close(rtn);
}

// Global Instruction Instrumentation
VOID InstrumentInstruction(INS ins, VOID* v) {
    INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)CountInstructions, IARG_END);
    if (INS_IsMemoryRead(ins)) INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)RecordMemoryAccess, IARG_MEMORYREAD_EA, IARG_END);
    if (INS_IsMemoryWrite(ins)) INS_InsertCall(ins, IPOINT_BEFORE, (AFUNPTR)RecordMemoryAccess, IARG_MEMORYWRITE_EA, IARG_END);
}

bool isFileEmpty(const string& filename) { ifstream f(filename); return f.peek() == ifstream::traits_type::eof(); }

VOID PrintFinalReport(INT32 code, VOID* v) {
    bool h1 = isFileEmpty("results.csv");
    bool h2 = isFileEmpty("policy_comparison.csv");
    bool h3 = isFileEmpty("benchmark_summary.csv");

    ofstream r1("results.csv", ios::app);
    ofstream r2("policy_comparison.csv", ios::app);
    ofstream r3("benchmark_summary.csv", ios::app);

    if (h1) r1 << "Function,Instructions,MemoryAccesses,L1Hits,L1Misses,L2Hits,L2Misses,SpatialHitPercent,TemporalHitPercent\n";
    if (h2) r2 << "Function,LRU,ApproxLRU,FIFO,Random\n";
    if (h3) r3 << "Function,L1MissRate,L2MissRate,SpatialLocality,TemporalLocality,BestPolicy\n";

    for (auto const& [name, f] : functionMap) {
        // Double check to only include functions with substantial activity
        if (f->instructions < 10) continue; 
        
        double sPerc = f->memoryAccesses > 0 ? (f->spatialHits * 100.0 / f->memoryAccesses) : 0;
        double tPerc = f->memoryAccesses > 0 ? (f->temporalHits * 100.0 / f->memoryAccesses) : 0;
        double l1Rate = f->memoryAccesses > 0 ? (f->l1Misses * 100.0 / f->memoryAccesses) : 0;
        double l2Rate = f->l1Misses > 0 ? (f->l2Misses * 100.0 / f->l1Misses) : 0;

        r1 << f->name << "," << f->instructions << "," << f->memoryAccesses << "," << f->l1Hits << "," << f->l1Misses << "," 
           << f->l2Hits << "," << f->l2Misses << "," << sPerc << "," << tPerc << "\n";
           
        r2 << f->name << "," << (f->exactMisses*100.0/f->memoryAccesses) << "," << (f->approxMisses*100.0/f->memoryAccesses) << ","
           << (f->fifoMisses*100.0/f->memoryAccesses) << "," << (f->randomMisses*100.0/f->memoryAccesses) << "\n";
           
        r3 << f->name << "," << l1Rate << "," << l2Rate << "," << sPerc << "," << tPerc << "," << f->getBestPolicy() << "\n";
    }
}

int main(int argc, char* argv[]) {
    PIN_InitSymbols();
    if (PIN_Init(argc, argv)) return 1;
    l1Cache = new Cache(l1Config); l2Cache = new Cache(l2Config);
    compConfig.policy = "EXACT"; compExactCache = new Cache(compConfig);
    compConfig.policy = "APPROX"; compApproxCache = new Cache(compConfig);
    compConfig.policy = "FIFO"; compFifoCache = new Cache(compConfig);
    compConfig.policy = "RANDOM"; compRandomCache = new Cache(compConfig);

    RTN_AddInstrumentFunction(InstrumentRoutine, 0);
    INS_AddInstrumentFunction(InstrumentInstruction, 0); 
    PIN_AddFiniFunction(PrintFinalReport, 0);

    PIN_StartProgram(); return 0;
}