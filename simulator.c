/*
- Project 1
- EECS 370 LC-2K Instruction-level simulator
 *
- Make sure to NOT modify printState or any of the associated functions
 */

#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

//DO NOT CHANGE THE FOLLOWING DEFINITIONS 

// Machine Definitions
#define MEMORYSIZE 65536 /* maximum number of words in memory (maximum number of lines in a given file)*/
#define NUMREGS 8 /*total number of machine registers [0,7]*/

// File Definitions
#define MAXLINELENGTH 1000 /* MAXLINELENGTH is the max number of characters we read */

typedef struct 
stateStruct {
    int pc;
    int mem[MEMORYSIZE];
    int reg[NUMREGS];
    int numMemory;
    int numInstructionsExecuted;
} stateType;

void printState(stateType *);

void printSimStats(stateType *);

static inline int convertNum(int32_t);

static int endsWith(char *, char *);

extern void cache_init(int blockSize, int numSets, int blocksPerSet);
extern int cache_access(int addr, int write_flag, int write_data);
extern void printStats();
static stateType state;
static int num_mem_accesses = 0;
int mem_access(int addr, int write_flag, int write_data) {
    ++num_mem_accesses;
    if (write_flag) {
        state.mem[addr] = write_data;
        if(state.numMemory <= addr) {
            state.numMemory = addr + 1;
        }
    }
    return state.mem[addr];
}
int get_num_mem_accesses(){
	return num_mem_accesses;
}


int 
main(int argc, char **argv)
{
    char line[MAXLINELENGTH];
    FILE *filePtr;

    if (argc != 5) {
        printf("error: usage: %s <machine-code file> <blockSizeInWords> <numberOfSets> <blocksPerSet>\n", argv[0]);
        exit(1);
    }

    if (!endsWith(argv[1], ".mc")) {
        printf("warning: machine code file does not end with .mc\n");
    }

    filePtr = fopen(argv[1], "r");
    if (filePtr == NULL) {
        printf("error: can't open file %s , please ensure you are providing the correct path", argv[1]);
        perror("fopen");
        exit(2);
    }


    /* read the entire machine-code file into memory */
    for (state.numMemory=0; fgets(line, MAXLINELENGTH, filePtr) != NULL; state.numMemory++) {
		    if (state.numMemory >= MEMORYSIZE) {
			      fprintf(stderr, "exceeded memory size\n");
			      exit(2);
		    }
		    if (sscanf(line, "%x", state.mem+state.numMemory) != 1) {
			      fprintf(stderr, "error in reading address %d\n", state.numMemory);
			      exit(2);
		    }
    }

    //Your code ends here! 

    int blockSize = atoi(argv[2]);
    int numSets = atoi(argv[3]);
    int blocksPerSet = atoi(argv[4]);
    cache_init(blockSize, numSets, blocksPerSet);

    state.pc = 0; 
    for (int i = 0; i < 8; i++)
    {
        state.reg[i] = 0;
    }

    while (1)
    {
        state.reg[0] = 0;

        int instr = cache_access(state.pc, 0, 0);
        int opcode = (instr >> 22) & 0x7; 

        if (opcode == 0)
        {
            int regA = (instr >> 19) & 0x7;
            int regB = (instr >> 16) & 0x7; 
            int destReg = instr & 0x7; 

            state.reg[destReg] = state.reg[regA] + state.reg[regB]; 

            state.pc++;
        }

        if (opcode == 1)
        {
            int regA = (instr >> 19) & 0x7;
            int regB = (instr >> 16) & 0x7;
            int destReg = instr & 0x7;

            state.reg[destReg] = ~(state.reg[regA] | state.reg[regB]);
            
            state.pc++;
        }

        if (opcode == 2)
        {
            int offset = convertNum(instr & 0xFFFF);
            int regA = (instr >> 19) & 0x7;
            int regB = (instr >> 16) & 0x7;

            state.reg[regB] = cache_access(state.reg[regA] + offset, 0, 0);

            state.pc++;
        }

        if (opcode == 3)
        {
            int offset = convertNum(instr & 0xFFFF);
            int regA = (instr >> 19) & 0x7;
            int regB = (instr >> 16) & 0x7;

            cache_access(state.reg[regA] + offset, 1, state.reg[regB]);
            
            state.pc++;
        }

        if (opcode == 4)
        {
            int regA = (instr >> 19) & 0x7;
            int regB = (instr >> 16) & 0x7;
            int offset = convertNum(instr & 0xFFFF);

            if (state.reg[regA] == state.reg[regB])
            {
                state.pc += offset;
            }

            state.pc++;
        }

        if (opcode == 5)
        {
            int regA = (instr >> 19) & 0x7;
            int regB = (instr >> 16) & 0x7;

            int targetPC = state.reg[regA];
            state.reg[regB] = state.pc + 1;
            state.pc = targetPC;
        }

        if (opcode == 6)
        {
            state.pc++;
            state.numInstructionsExecuted++;
            printSimStats(&state);
            printState(&state);
            printStats();
            printf("$$$ Main memory words accessed: %d\n", get_num_mem_accesses());
            break;
        }

        if (opcode == 7)
        {
            state.pc++;
        }

        state.numInstructionsExecuted++;
    }

    fclose(filePtr);
    return(0);
}

/*
- DO NOT MODIFY ANY OF THE CODE BELOW. 
*/

void printState(stateType *statePtr) {
    int i;
    printf("\n@@@\nstate:\n");
    printf("\tpc %d\n", statePtr->pc);
    printf("\tmemory:\n");
    for (i=0; i<statePtr->numMemory; i++) {
        printf("\t\tmem[ %d ] 0x%08X\n", i, statePtr->mem[i]);
    }
    printf("\tregisters:\n");
	  for (i=0; i<NUMREGS; i++) {
	      printf("\t\treg[ %d ] %d\n", i, statePtr->reg[i]);
	  }
    printf("end state\n");
}

// convert a 16-bit number into a 32-bit Linux integer
static inline int convertNum(int num) 
{
    return num - ( (num & (1<<15)) ? 1<<16 : 0 );
}

/*
- print end of run statistics like in the spec. **This is not required**,
- but is helpful in debugging.
- This should be called once a halt is reached.
- DO NOT delete this function, or else it won't compile.
- DO NOT print "@@@" or "end state" in this function
 */
void printSimStats(stateType *statePtr)
{
    printf("machine halted\n");
    printf("total of %d instructions executed\n", statePtr->numInstructionsExecuted);
    printf("final state of machine:\n");
}

// Returns 1 if string ends with substr, 0 otherwise
static int endsWith(char *string, char *substr)
{
    size_t stringLen = strlen(string);
    size_t substrLen = strlen(substr);
    if (stringLen < substrLen) {
        return 0; // string too short
    }
    char *stringEnd = string + stringLen - substrLen;
    if (strcmp(stringEnd, substr) == 0) {
        return 1;
    }
    return 0;
}

/*
- Write any helper functions that you wish down here. 
*/