/**
 * Project 2
 * LC-2K Linker
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MAXSIZE 500
#define MAXLINELENGTH 1000
#define MAXFILES 6

static inline void printHexToFile(FILE *, int);
static int endsWith(char *, char *);

typedef struct FileData FileData;
typedef struct SymbolTableEntry SymbolTableEntry;
typedef struct RelocationTableEntry RelocationTableEntry;
typedef struct CombinedFiles CombinedFiles;

struct SymbolTableEntry {
	char label[7];
	char location;
	unsigned int offset;
};

struct RelocationTableEntry {
    unsigned int file;
	unsigned int offset;
	char inst[6];
	char label[7];
};

struct FileData {
	unsigned int textSize;
	unsigned int dataSize;
	unsigned int symbolTableSize;
	unsigned int relocationTableSize;
	unsigned int textStartingLine; // in final executable
	unsigned int dataStartingLine; // in final executable
	int text[MAXSIZE];
	int data[MAXSIZE];
	SymbolTableEntry symbolTable[MAXSIZE];
	RelocationTableEntry relocTable[MAXSIZE];
};

struct CombinedFiles {
	unsigned int textSize;
	unsigned int dataSize;
	unsigned int symbolTableSize;
	unsigned int relocationTableSize;
	int text[MAXSIZE * MAXFILES];
	int data[MAXSIZE * MAXFILES];
	SymbolTableEntry symbolTable[MAXSIZE * MAXFILES];
	RelocationTableEntry relocTable[MAXSIZE * MAXFILES];
};

int main(int argc, char *argv[]) {
	char *inFileStr, *outFileStr;
	FILE *inFilePtr, *outFilePtr; 
	unsigned int i, j;

    if (argc <= 2 || argc > 8 ) {
        printf("error: usage: %s <MAIN-object-file> ... <object-file> ... <machine-code-file>, with at most 5 object files\n",
				argv[0]);
		exit(1);
	}

	outFileStr = argv[argc - 1];
    if (endsWith(outFileStr, ".obj")) {
        printf("error: no machine code file given\n");
        exit(1);
    }

	outFilePtr = fopen(outFileStr, "w");
	if (outFilePtr == NULL) {
		printf("error in opening %s\n", outFileStr);
		exit(1);
	}

	FileData files[MAXFILES];

	// read in all files and combine into a "master" file
	for (i = 0; i < argc - 2; ++i) {
		inFileStr = argv[i+1];

		inFilePtr = fopen(inFileStr, "r");
		printf("opening %s\n", inFileStr);

		if (inFilePtr == NULL) {
			printf("error in opening %s\n", inFileStr);
			exit(1);
		}

		char line[MAXLINELENGTH];
		unsigned int textSize, dataSize, symbolTableSize, relocationTableSize;

		// parse first line of file
		fgets(line, MAXSIZE, inFilePtr);
		sscanf(line, "%d %d %d %d",
				&textSize, &dataSize, &symbolTableSize, &relocationTableSize);

		files[i].textSize = textSize;
		files[i].dataSize = dataSize;
		files[i].symbolTableSize = symbolTableSize;
		files[i].relocationTableSize = relocationTableSize;

		// read in text section
		int instr;
		for (j = 0; j < textSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			instr = strtol(line, NULL, 0);
			files[i].text[j] = instr;
		}

		// read in data section
		int data;
		for (j = 0; j < dataSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			data = strtol(line, NULL, 0);
			files[i].data[j] = data;
		}

		// read in the symbol table
		char label[7];
		char type;
		unsigned int addr;
		for (j = 0; j < symbolTableSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			sscanf(line, "%s %c %d",
					label, &type, &addr);
			files[i].symbolTable[j].offset = addr;
			strcpy(files[i].symbolTable[j].label, label);
			files[i].symbolTable[j].location = type;
		}

		// read in relocation table
		char opcode[7];
		for (j = 0; j < relocationTableSize; ++j) {
			fgets(line, MAXLINELENGTH, inFilePtr);
			sscanf(line, "%d %s %s",
					&addr, opcode, label);
			files[i].relocTable[j].offset = addr;
			strcpy(files[i].relocTable[j].inst, opcode);
			strcpy(files[i].relocTable[j].label, label);
			files[i].relocTable[j].file	= i;
		}
		fclose(inFilePtr);
	} // end reading files

	// *** INSERT YOUR CODE BELOW ***
	//    Begin the linking process
	//    Happy coding!!!

	// compute files[i].textStartingLine & files[i].dataStartingLine
	int numFiles = argc - 2;

	files[0].textStartingLine = 0;

	for (int i = 1; i < numFiles; i++)
	{
		files[i].textStartingLine = files[i - 1].textStartingLine + files[i - 1].textSize;
	}

	files[0].dataStartingLine = files[numFiles - 1].textStartingLine + files[numFiles - 1].textSize;

	for (int i = 1; i < numFiles; i++)
	{
		files[i].dataStartingLine = files[i - 1].dataStartingLine + files[i - 1].dataSize;
	}

	// compute stackAddress
	int stackAddress = files[numFiles - 1].dataStartingLine + files[numFiles - 1].dataSize;

	// check for Stack label defined
	for (int i = 0; i < numFiles; i++)
	{
		for (int j = 0; j < files[i].symbolTableSize; j++)
		{
			SymbolTableEntry entry = files[i].symbolTable[j];

			if (!strcmp(entry.label, "Stack") && entry.location != 'U')
			{
				printf("Stack label defined in file \n");
				exit(1);
			}
		}
	}

	// construct master file
	CombinedFiles combined;

	int totalTextSize = 0;
	int totalDataSize = 0; 

	for (int i = 0; i < numFiles; i++)
	{
		totalTextSize += files[i].textSize;
		totalDataSize += files[i].dataSize;
	}

	combined.textSize = totalTextSize;
	combined.dataSize = totalDataSize;

	int symbolTableSize = 0;
	int relocTableSize = 0; 

	for (int i = 0; i < numFiles; i++)
	{
		for (int j = 0; j < files[i].textSize; j++)
		{
			combined.text[files[i].textStartingLine + j] = files[i].text[j];
		}

		for (int j = 0; j < files[i].dataSize; j++)
		{
			combined.data[files[i].dataStartingLine - combined.textSize + j] = files[i].data[j];
		}

		for (int j = 0; j < files[i].symbolTableSize; j++)
		{
			SymbolTableEntry entry = files[i].symbolTable[j];

			if (entry.location == 'T')
			{
				entry.offset += files[i].textStartingLine;
			}
			else if (entry.location == 'D')
			{
				entry.offset += files[i].dataStartingLine;
			}

			if (entry.location != 'U')
			{
				for (int k = 0; k < symbolTableSize; k++)
				{
					if (!strcmp(entry.label, combined.symbolTable[k].label))
					{
						printf("Duplicate defined label. \n");
						exit(1);
					}
				}

				combined.symbolTable[symbolTableSize] = entry; 
				symbolTableSize++;
			}
		}

		for (int j = 0; j < files[i].relocationTableSize; j++)
		{
			RelocationTableEntry entry = files[i].relocTable[j];

			if (!strcmp(entry.inst, ".fill"))
			{
				entry.offset += files[i].dataStartingLine;
			}
			else
			{
				entry.offset += files[i].textStartingLine;
			}

			combined.relocTable[relocTableSize] = entry;
			relocTableSize++;
		}
	}

	combined.symbolTableSize = symbolTableSize;
	combined.relocationTableSize = relocTableSize;

	// loop through relocTable. if entry = "Stack", resolve stackAddress into temp var. 
	// else resolve with information from symbolTable for that label. if label not found in symbol table, error.

	for (int i = 0; i < combined.relocationTableSize; i++)
	{
		int symbolAddress = -1; 

		if (!strcmp(combined.relocTable[i].label, "Stack"))
		{
			symbolAddress = stackAddress;
		}
		else
		{
			for (int j = 0; j < combined.symbolTableSize; j++)
			{
				if (!strcmp(combined.relocTable[i].label, combined.symbolTable[j].label) && combined.symbolTable[j].location != 'U')
				{
					symbolAddress = combined.symbolTable[j].offset;
					break;
				}
			}
		}

		// fix local labels
		if (symbolAddress == -1)
		{
			if (combined.relocTable[i].label[0] >= 'a' && combined.relocTable[i].label[0] <= 'z')
			{
				int fileNumber = combined.relocTable[i].file;

				if (!strcmp(combined.relocTable[i].inst, ".fill"))
				{
					int dataIndex = combined.relocTable[i].offset - combined.textSize;
					int originalValue = combined.data[dataIndex];
					int fileTextSize = files[fileNumber].textSize;

					if (originalValue >= fileTextSize)
					{
						combined.data[dataIndex] = originalValue - fileTextSize + files[fileNumber].dataStartingLine;
					}
					else
					{
						combined.data[dataIndex] = originalValue + files[fileNumber].textStartingLine;
					}
				}
				else
				{
					int instructionAddress = combined.relocTable[i].offset;
					int instruction = combined.text[instructionAddress];

					__int16_t originalOffset = instruction & 0xFFFF;

					int fileTextSize = files[fileNumber].textSize;
					int newOffset = 0; 

					if (originalOffset >= fileTextSize)
					{
						newOffset = originalOffset - fileTextSize + files[fileNumber].dataStartingLine;
					}
					else
					{
						newOffset = originalOffset + files[fileNumber].textStartingLine;
					}

					combined.text[instructionAddress] = (instruction & 0xFFFF0000) | (newOffset & 0xFFFF);
				}
			}
			else
			{
				printf("Undefined label that is not Stack: %s\n", combined.relocTable[i].label);
				exit(1);
			}
		}
		else
		{
			// fix reloc entries. each entry gets the instruction appended with the new symbol address

			if (!strcmp(combined.relocTable[i].inst, ".fill"))
			{
				int dataIndex = combined.relocTable[i].offset - combined.textSize;
				combined.data[dataIndex] = symbolAddress;
			}
			else
			{
				int instructionAddress = combined.relocTable[i].offset;
				int instruction = combined.text[instructionAddress];

				combined.text[instructionAddress] = (instruction & 0xFFFF0000) | (symbolAddress & 0xFFFF);
			}
		}
	}

	// print out text and data section in hex
	for (int i = 0; i < combined.textSize; i++)
	{
		printHexToFile(outFilePtr, combined.text[i]);
	}
	for (int i = 0; i < combined.dataSize; i++)
	{
		printHexToFile(outFilePtr, combined.data[i]);
	}

	fclose(outFilePtr);
	return 0;

    /* here is an example of using printHexToFile. This will print a
       machine code word / number in the proper hex format to the output file */
    // printHexToFile(outFilePtr, 123);

} // main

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