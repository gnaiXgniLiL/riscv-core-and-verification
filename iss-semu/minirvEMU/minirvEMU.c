#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define MEM_WORDS (1024 * 1024) // 4 MB，足够装下测试程序和数据/栈


uint32_t PC = 0;
uint32_t R[32] = {0};
uint32_t M[MEM_WORDS] = {0};


static void load_bin(const char *path) {
  FILE *fp = fopen(path, "rb");
  if (fp == NULL) {
    perror("fopen");
    exit(1);
  }
  size_t n = fread(M, 1, sizeof(M), fp);
  if (n == 0) {
    fprintf(stderr, "Empty or unreadable file: %s\n", path);
    fclose(fp);
    exit(1);
  }
  fclose(fp);
}


void inst_cycle(){
	uint32_t inst = M[PC >> 2]; /*Fetch*/
	uint32_t opcode = inst & 0x7f;/*Decode:Get opcode*/
	uint32_t funct3 = (inst >> 12) & 0x7;
	uint32_t funct7 = (inst >> 25) & 0x7f;

	if(opcode == 0x13 && funct3 == 0x0){/*addi*/
		uint32_t rd  = (inst >> 7) & 0x1f;
		uint32_t rs1 = (inst >> 15) & 0x1f;
		uint32_t imm = (int32_t)inst >> 20;

		if(rd != 0)
			R[rd] = R[rs1] + (uint32_t)imm;
		PC += 4;
	}
	else if(opcode == 0x67 && funct3 == 0x0){/*jalr*/ 
		uint32_t rd  = (inst >> 7) & 0x1f;
    uint32_t rs1 = (inst >> 15) & 0x1f;
		uint32_t imm = (uint32_t)((int32_t)inst >> 20);
		uint32_t target = (R[rs1] + imm) & ~1u;
		if(rd != 0){
			R[rd] = PC + 4;
		}
		PC = target;
	}

	else if(opcode == 0x33 && funct3 == 0x0 && funct7 == 0x0){/*add*/
		uint32_t rd = (inst >> 7) & 0x1f;
		uint32_t rs1 = (inst >> 15) & 0x1f;
		uint32_t rs2 = (inst >> 20) & 0x1f;
		if(rd != 0)
			R[rd] = R[rs1] + R[rs2];
		PC += 4;
	}

	else if(opcode == 0x37){/*lui*/
		uint32_t rd = (inst >> 7) & 0x1f;
		uint32_t imm = inst & 0xfffff000u;
		if(rd != 0)
			R[rd] = imm;
		PC += 4;
	}

	else if(opcode == 0x03 && funct3 == 0x2){/*lw*/
		uint32_t rd = (inst >> 7) & 0x1f;
		uint32_t rs1 = (inst >> 15) & 0x1f;
		uint32_t imm = (uint32_t)((int32_t)inst >> 20);

		if(rd != 0){
			uint32_t addr = R[rs1] + imm;
			R[rd] = M[addr >> 2];
		}
		PC += 4;
	}

	else if(opcode == 0x03 && funct3 == 0x4){/*lbu*/
		uint32_t rd = (inst >> 7) & 0x1f;
		uint32_t rs1 = (inst >> 15) & 0x1f;
		uint32_t imm = (uint32_t)((int32_t)inst >> 20);

		if(rd != 0){
			uint32_t addr = R[rs1] + imm;
			uint32_t word = M[addr >> 2];
			uint32_t shift = (addr & 0x3) * 8;
			R[rd] = (word >> shift) & 0xffu;
		}
		PC += 4;
	}

	else if(opcode == 0x23 && funct3 == 0x2){/*sw*/
		uint32_t rs1 = (inst >> 15) & 0x1f;
		uint32_t rs2 = (inst >> 20) & 0x1f;
		uint32_t imm12 = (((inst >> 25) & 0x7f) << 5) | ((inst >> 7) & 0x1f);
		uint32_t imm = (uint32_t)((int32_t)(imm12 << 20) >> 20);
		uint32_t addr = R[rs1] + imm;
		M[addr >> 2] = R[rs2];
		PC += 4;
	}

	else if(opcode == 0x23 && funct3 == 0x0){/*sb*/
		uint32_t rs1 = (inst >> 15) & 0x1f;
		uint32_t rs2 = (inst >> 20) & 0x1f;
		uint32_t imm12 = (((inst >> 25) & 0x7f) << 5) | ((inst >> 7) & 0x1f);
		uint32_t imm = (uint32_t)((int32_t)(imm12 << 20) >> 20);
		uint32_t addr = R[rs1] + imm;
		uint32_t shift = (addr & 0x3) * 8;
		M[addr >> 2] = (M[addr >> 2] & ~(0xffu << shift)) | ((R[rs2] & 0xffu) << shift);
		PC += 4;
	}	

	else if(inst == 0x00100073){/*ebrake*/
		if(R[10] == 0)
			printf("HIT GOOD TRAP at PC = 0x%x\n", PC);
		else
			printf("HIT BAD TRAP (a0 = %u) at PC = 0x%x\n", R[10], PC);
		exit(R[10] != 0);
	}
}


int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(stderr, "Usage: %s <program.bin>\n", argv[0]);
    return 1;
  }
  load_bin(argv[1]);
	M[0x224 >> 2] = 0x00100073;

  for (int i = 0; i < 100000; i++) {
    inst_cycle();
  }
  printf("PC = 0x%x, R[0] = %u, R[1](ra) = 0x%x, R[10](a0) = %u\n",
         PC, R[0], R[1], R[10]);
  return 0;
}
