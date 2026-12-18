#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

uint8_t PC = 0;
uint8_t R[4] = {0};
uint8_t M[16] = {
	0x90,
	0xa0,
	0xb1,
	0x17,
	0x29,
	0xcd,
	0x42,
	0x80,/*edge condition: n = 1*/
	0xe3
};
void inst_cycle(){
	uint8_t inst = M[PC]; /*Fetch*/
	uint8_t opcode = (inst >> 6) & 0x3;/*Decode:Get opcode*/
	
	if(opcode == 0){/*add*/
		uint8_t rd = (inst >> 4) & 0x3;
		uint8_t rs1 = (inst >> 2) & 0x3;
	 	uint8_t rs2 = inst & 0x3;
		R[rd] = R[rs1] + R[rs2];
		PC = PC + 1;
	}
	if(opcode == 1){/*out*/
		uint8_t rs2 = inst & 0x3;
		printf("out = %d\n",R[rs2]);
		PC = PC + 1;
	}

	if(opcode == 2){/*li*/
		uint8_t rd = (inst >> 4) & 0x3;
		uint8_t imm = inst & 0xf;
		R[rd] = imm;
		PC = PC + 1;
	}
	if(opcode == 3){/*bner0*/
		uint8_t addr = (inst >>2) & 0xf;	
		uint8_t rs2 = inst & 0x3;
		if(R[0] != R[rs2])
			PC = addr;
		else
			PC = PC + 1;
	}
}

int main(int argc, char *argv[]){
	R[0] = (uint8_t)atoi(argv[1]);

	for(int i = 0; i<1000; i++){
		inst_cycle();
	}
	/*	printf("PC = %d, R[0] = %d, R[1] = %d, R[2] = %d\n", PC, R[0], R[1], R[2]);*/
	return 0;
}











