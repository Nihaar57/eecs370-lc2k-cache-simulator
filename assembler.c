/**
 * Project 1
 * Assembler code fragment for LC-2K
 */

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

//Every LC2K file will contain less than 1000 lines of assembly.
#define MAXLINELENGTH 1000

struct Symbol
{
    char name[7];
    int address;
};

int readAndParse(FILE *, char *, char *, char *, char *, char *);
static void checkForBlankLinesInCode(FILE *inFilePtr);
static inline int isNumber(char *);
static inline void printHexToFile(FILE *, int);
static int endsWith(char *, char *);
static bool isValidRegister(char * myRegister);
static int symbolicToNumeric (char *symbol, struct Symbol symbolVector[], int totalLines, int *value);

int main(int argc, char **argv)
{
    char *inFileString, *outFileString;
    FILE *inFilePtr, *outFilePtr;
    char label[MAXLINELENGTH], opcode[MAXLINELENGTH], arg0[MAXLINELENGTH], arg1[MAXLINELENGTH], arg2[MAXLINELENGTH];

    if (argc != 3) 
    {
        printf("error: usage: %s <assembly-code-file> <machine-code-file>\n", argv[0]);
        exit(1);
    }

    inFileString = argv[1];
    outFileString = argv[2];

    if (!endsWith(inFileString, ".as") && !endsWith(inFileString, ".s") && !endsWith(inFileString, ".lc2k")) 
    {
        printf("warning: assembly code file does not end with .as, .s, or .lc2k\n");
    }

    if (!endsWith(outFileString, ".mc")) 
    {
        printf("error: machine code file must end with .mc\n");
        exit(1);
    }

    inFilePtr = fopen(inFileString, "r");
    if (inFilePtr == NULL) 
    {
        printf("error in opening %s\n", inFileString);
        exit(1);
    }

    // Check for blank lines in the middle of the code.
    checkForBlankLinesInCode(inFilePtr);

    outFilePtr = fopen(outFileString, "w");
    if (outFilePtr == NULL) {
        printf("error in opening %s\n", outFileString);
        exit(1);
    }

    int PC = 0; 
    int totalLines = 0;

    struct Symbol symbolVector[1000] = {0};

    while (readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2))
    {
        if (label[0] != '\0')
        {
            for (int i = 0; i < PC; i++)
            {
                if (!strcmp(symbolVector[i].name, label))
                {
                    printf("Duplicate defined label.");
                    exit(1);
                }
            }
            strcpy(symbolVector[PC].name, label);
            symbolVector[PC].address = PC;  
        }
        PC++;
    }

    totalLines = PC;
    PC = 0;
    rewind(inFilePtr);

    int instruction = 0;

    while (readAndParse(inFilePtr, label, opcode, arg0, arg1, arg2))
    {
        if (!strcmp(opcode, "b"))
        {
            strcpy(arg2, arg0);
            strcpy(opcode, "beq");
            strcpy(arg0, "0");
            strcpy(arg1, "0");
        }
        else if (!strcmp(opcode, "jump"))
        {
            strcpy(opcode, "jalr");
            strcpy(arg1, "0");
        }
        
        if (!strcmp(opcode, ".fill"))
        {
            if (isNumber(arg0))
            {
                instruction = atoi(arg0);
            }
            else
            {
                int value = 0;
                int result = symbolicToNumeric(arg0, symbolVector, totalLines, &value);
                if (result == -1)
                {
                    printf("Undefined label.");
                    exit(1);
                }
                instruction = value;
            }
        }
        else if (!strcmp(opcode, "add"))
        {
            if (!isValidRegister(arg0) || !isValidRegister(arg1) || !isValidRegister(arg2))
            {
                printf("Invalid register argument.");
                exit(1);
            }
            instruction = (atoi(arg0) << 19) | (atoi(arg1) << 16) | atoi(arg2);
        }
        else if (!strcmp(opcode, "nor"))
        {
            if (!isValidRegister(arg0) || !isValidRegister(arg1) || !isValidRegister(arg2))
            {
                printf("Invalid register argument.");
                exit(1);
            }
            instruction = (1 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16) | atoi(arg2);
        }
        else if (!strcmp(opcode, "lw"))
        {
            if (!isValidRegister(arg0) || !isValidRegister(arg1))
            {
                printf("Invalid register argument.");
                exit(1);
            }
            if (isNumber(arg2))
            {
                if (atoi(arg2) < -32768 || atoi(arg2) > 32767)
                {
                    printf("Offset exceeds 16 bits.");
                    exit(1);   
                }       
                instruction = (2 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16) | (atoi(arg2) & 0xFFFF);
            }
            else
            {
                int offset = 0;
                int result = symbolicToNumeric(arg2, symbolVector, totalLines, &offset);
                if (result == -1)
                {
                    printf("Undefined label.");
                    exit(1);
                }
                if (offset < -32768 || offset > 32767)
                {
                    printf("Offset exceeds 16 bits.");
                    exit(1);
                }
                instruction = (2 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16) | (offset & 0xFFFF);
            }
        }
        else if (!strcmp(opcode, "sw"))
        {
            if (!isValidRegister(arg0) || !isValidRegister(arg1))
            {
                printf("Invalid register argument.");
                exit(1);
            }
            if (isNumber(arg2))
            {
                if (atoi(arg2) < -32768 || atoi(arg2) > 32767)
                {
                    printf("Offset exceeds 16 bits.");
                    exit(1);   
                }       
                instruction = (3 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16) | (atoi(arg2) & 0xFFFF);
            }
            else
            {
                int offset = 0;
                int result = symbolicToNumeric(arg2, symbolVector, totalLines, &offset);
                if (result == -1)
                {
                    printf("Undefined label.");
                    exit(1);
                }
                if (offset < -32768 || offset > 32767)
                {
                    printf("Offset exceeds 16 bits.");
                    exit(1);
                }
                instruction = (3 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16) | (offset & 0xFFFF);
            }
        }
        else if (!strcmp(opcode, "beq"))
        {
            if (!isValidRegister(arg0) || !isValidRegister(arg1))
            {
                printf("Invalid register argument.");
                exit(1);
            }
            if (isNumber(arg2))
            {
                if (atoi(arg2) < -32768 || atoi(arg2) > 32767)
                {
                    printf("Offset exceeds 16 bits.");
                    exit(1);   
                }       
                instruction = (4 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16) | (atoi(arg2) & 0xFFFF);
            }
            else
            {
                int offset = 0;
                int result = symbolicToNumeric(arg2, symbolVector, totalLines, &offset);
                if (result == -1)
                {
                    printf("Undefined label.");
                    exit(1);
                }

                offset -= (PC + 1);

                if (offset < -32768 || offset > 32767)
                {
                    printf("Offset exceeds 16 bits.");
                    exit(1);
                }
                instruction = (4 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16) | (offset & 0xFFFF);
            }
        }
        else if (!strcmp(opcode, "jalr"))
        {
            if (!isValidRegister(arg0) || !isValidRegister(arg1))
            {
                printf("Invalid register argument.");
                exit(1);
            }
            instruction = (5 << 22) | (atoi(arg0) << 19) | (atoi(arg1) << 16);
        }
        else if (!strcmp(opcode, "halt"))
        {
            instruction = (6 << 22);
        }
        else if (!strcmp(opcode, "noop"))
        {
            instruction = (7 << 22);
        }
        else
        {
            printf("Unrecognized opcode.\n");
            exit(1);
        }

        printHexToFile(outFilePtr, instruction);
        PC++;
    }

    return(0);
}

// Returns non-zero if the line contains only whitespace.
static int lineIsBlank(char *line) {
    char whitespace[4] = {'\t', '\n', '\r', ' '};
    int nonempty_line = 0;
    for(int line_idx=0; line_idx < strlen(line); ++line_idx) {
        int line_char_is_whitespace = 0;
        for(int whitespace_idx = 0; whitespace_idx < 4; ++ whitespace_idx) {
            if(line[line_idx] == whitespace[whitespace_idx]) {
                line_char_is_whitespace = 1;
                break;
            }
        }
        if(!line_char_is_whitespace) {
            nonempty_line = 1;
            break;
        }
    }
    return !nonempty_line;
}

// Exits 2 if file contains an empty line anywhere other than at the end of the file.
// Note calling this function rewinds inFilePtr.
static void checkForBlankLinesInCode(FILE *inFilePtr) {
    char line[MAXLINELENGTH];
    int blank_line_encountered = 0;
    int address_of_blank_line = 0;
    rewind(inFilePtr);

    for(int address = 0; fgets(line, MAXLINELENGTH, inFilePtr) != NULL; ++address) {
        // Check for line too long
        if (strlen(line) >= MAXLINELENGTH-1) {
            printf("error: line too long\n");
            exit(1);
        }

        // Check for blank line.
        if(lineIsBlank(line)) {
            if(!blank_line_encountered) {
                blank_line_encountered = 1;
                address_of_blank_line = address;
            }
        } else {
            if(blank_line_encountered) {
                printf("Invalid Assembly: Empty line at address %d\n", address_of_blank_line);
                exit(2);
            }
        }
    }
    rewind(inFilePtr);
}


/*
* NOTE: The code defined below is not to be modifed as it is implimented correctly.
*/

/*
 * Read and parse a line of the assembly-language file.  Fields are returned
 * in label, opcode, arg0, arg1, arg2 (these strings must have memory already
 * allocated to them).
 *
 * Return values:
 *     0 if reached end of file
 *     1 if all went well
 *
 * exit(1) if line is too long.
 */
int
readAndParse(FILE *inFilePtr, char *label, char *opcode, char *arg0,
    char *arg1, char *arg2)
{
    char line[MAXLINELENGTH];
    char *ptr = line;

    /* delete prior values */
    label[0] = opcode[0] = arg0[0] = arg1[0] = arg2[0] = '\0';

    /* read the line from the assembly-language file */
    if (fgets(line, MAXLINELENGTH, inFilePtr) == NULL) {
	/* reached end of file */
        return(0);
    }

    /* check for line too long */
    if (strlen(line) == MAXLINELENGTH-1) {
	printf("error: line too long\n");
	exit(1);
    }

    // Ignore blank lines at the end of the file.
    if(lineIsBlank(line)) {
        return 0;
    }

    /* is there a label? */
    ptr = line;
    if (sscanf(ptr, "%[^\t\n ]", label)) {
	/* successfully read label; advance pointer over the label */
        ptr += strlen(label);
    }

    /*
     * Parse the rest of the line.  Would be nice to have real regular
     * expressions, but scanf will suffice.
     */
    sscanf(ptr, "%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]%*[\t\n\r ]%[^\t\n\r ]",
        opcode, arg0, arg1, arg2);

    return(1);
}

static inline int
isNumber(char *string)
{
    int num;
    char c;
    return((sscanf(string, "%d%c",&num, &c)) == 1);
}


// Prints a machine code word in the proper hex format to the file
static inline void 
printHexToFile(FILE *outFilePtr, int word) {
    fprintf(outFilePtr, "0x%08X\n", word);
}

// Returns 1 if string ends with substr, 0 otherwise
static int
endsWith(char *string, char *substr) {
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

static bool isValidRegister(char * myRegister)
{
    if (!isNumber(myRegister))
    {
        return false;
    }
    return atoi(myRegister) >= 0 && atoi(myRegister) <= 7;
}

static int symbolicToNumeric(char *symbol, struct Symbol symbolVector[], int totalLines, int *value)
{
    *value = 0;
    for (int i = 0; i < totalLines; i++)
    {
        if (!strcmp(symbol, symbolVector[i].name))
        {
            *value = symbolVector[i].address;
            return 0;
        }
    }
    return -1;
}