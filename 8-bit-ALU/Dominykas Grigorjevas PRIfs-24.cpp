//Dominykas Grigorjevas PRIfs-24

#include <iostream>

using namespace std;

bool NAND(bool x, bool y)
{
    if (x == 1 && y == 1)
        return 0;
    else
        return 1;
}

bool OR(bool x, bool y)
{
    return NAND(NAND(x, x), NAND(y, y));
}

bool AND(bool x, bool y)
{
    return NAND(NAND(x, y), NAND(x, y));
}

bool NOT(bool x)
{
    return NAND(x, x);
}

bool XOR(bool x, bool y)
{
    return NAND(NAND(x, NAND(x, y)), NAND(y, NAND(x, y)));
}

bool NOR(bool x, bool y)
{
    return NAND(NAND(NAND(x, x), NAND(y, y)), NAND(NAND(x, x), NAND(y, y)));
}

// ------------------------
// ----- 1 BITO SUMA ------
// ------------------------

void HALFADDER(bool x, bool y, bool& sum, bool& carry)
{
    sum = XOR(x, y);
    carry = AND(x, y);
}

void FULLADDER(bool x, bool y, bool carryIn, bool& sum, bool& CarryOut)
{
    bool carry1, carry2, sum1;
    HALFADDER(x, y, sum1, carry1);
    HALFADDER(sum1, carryIn, sum, carry2);
    CarryOut = OR(carry1, carry2);
}

// ------------------------
// ----- 1 BITO ALU ------
// ------------------------

bool MUX(bool invA, bool invB, bool AxorB, bool sum, bool M0, bool M1)
{
    return OR(OR(AND(invA, AND(NOT(M0), NOT(M1))), AND(invB, AND(NOT(M0), M1))), OR(AND(AxorB, AND(M0, NOT(M1))), AND(sum, AND(M0, M1))));
}

void ONEBITALU(bool A, bool B, bool ENA, bool ENB, bool M0, bool M1, bool CarryIn, bool& CarryOut, bool& Output)
{
    bool sum;
    FULLADDER(AND(A, ENA), AND(B, ENB), CarryIn, sum, CarryOut);
    Output = MUX(NAND(A, ENA), NAND(B, ENB), XOR(AND(A, ENA), AND(B, ENB)), sum, M0, M1);
}

void DECODER(bool D[], bool A, bool B, bool C)
{
    D[0] = AND(AND(NOT(A), NOT(B)), NOT(C));
    D[1] = AND(AND(NOT(A), NOT(B)), C);
    D[2] = AND(AND(NOT(A), B), NOT(C));
    D[3] = AND(AND(NOT(A), B), C);
    D[4] = AND(AND(A, NOT(B)), NOT(C));
    D[5] = AND(AND(A, NOT(B)), C);
    D[6] = AND(AND(A, B), NOT(C));
    D[7] = AND(AND(A, B), C);
}

void SHIFTER(bool A[], bool Output[], bool C)
{
    // 0 - right
    // 1 - left
    Output[0] = AND(A[1], C);
    for (int i = 0; i < 6; i++)
    {
        Output[i + 1] = OR(AND(A[i], NOT(C)), AND(A[i + 2], C));
    }
    Output[7] = AND(A[6], NOT(C));
}

void EIGHTBITALU(bool A[8], bool B[8], bool d0, bool d1, bool d2, bool Cntr, bool Output[], bool& CarryFlag, bool& F)
{
    bool* D = new bool[8];
    bool CarryOut = 0, OverflowFlag = 1;
    CarryFlag = 0;
    F = 0;
    
    for (int i = 0; i < 8; i++)
        D[i] = 0;
    DECODER(D, d0, d1, d2);
    
    // Control unit
    if (OR(OR(D[0], D[6]), D[7]))
    {
        cout << "Nėra operacijos" << endl;
        return;
    }
    if (D[1])
    {
        // -B
        // Invert
        for (int i = 7; i >= 0; i--)
        {
            ONEBITALU(0, B[i], 0, 1, 0, 1, 0, CarryOut, Output[i]);
        }
        // + 1
        bool CarryIn = 1;
        for (int i = 7; i >= 0; i--)
        {
            ONEBITALU(Output[i], 0, 1, 0, 1, 1, CarryIn, CarryOut, Output[i]);
            CarryIn = CarryOut;
        }
        
    }
    if (D[2])
    {
        // A == B
        for (int i = 7; i >= 0; i--)
        {
            ONEBITALU(A[i], B[i], 1, 1, 1, 0, 0, CarryOut, Output[i]);
        }
        F = NOR(OR(OR(Output[0], Output[1]), OR(Output[2], Output[3])), OR(OR(Output[4], Output[5]), OR(Output[6], Output[7])));
    }
    if (D[3])
    {
        // A + B
        bool CarryIn = 0;
        for (int i = 7; i >= 0; i--)
        {
            ONEBITALU(A[i], B[i], 1, 1, 1, 1, CarryIn, CarryOut, Output[i]);
            CarryIn = CarryOut;
        }
        CarryFlag = CarryOut;
        
    }
    if (D[4])
    {
        // A * B
        bool* tempOutput = new bool[8];
        
        for (int j = 0; j < 8; j++)
        {
            // B == 0
            for (int i = 7; i >= 0; i--)
            {
                ONEBITALU(B[i], 0, 1, 1, 1, 0, 0, CarryOut, tempOutput[i]);
            }
            F = NOR(OR(OR(tempOutput[0], tempOutput[1]), OR(tempOutput[2], tempOutput[3])), OR(OR(tempOutput[4], tempOutput[5]), OR(tempOutput[6], tempOutput[7])));
            
            if (F)
            {
                return;
            }
            CarryFlag = NOT(OverflowFlag);
            
            // S += A
            bool CarryIn = 0;
            for (int i = 7; i >= 0; i--)
            {
                tempOutput[i] = Output[i];
                ONEBITALU(tempOutput[i], A[i], 1, B[7], 1, 1, CarryIn, CarryOut, Output[i]);
                CarryIn = CarryOut;
            }
            
            // Overflow check
            // CarryOut == 1
            ONEBITALU(CarryOut, 1, 1, 1, 1, 0, 0, CarryIn, F);
            if (NOT(F))
            {
                CarryFlag = 1;
                return;
            }
            // A[0] == 1
            ONEBITALU(A[0], 1, 1, 1, 1, 0, 0, F, OverflowFlag);
            
            // Shift A, B
            SHIFTER(A, tempOutput, 1);
            for (int i = 0; i < 8; i++)
            {
                A[i] = tempOutput[i];
            }
            SHIFTER(B, tempOutput, 0);
            for (int i = 0; i < 8; i++)
            {
                B[i] = tempOutput[i];
            }
        }
    }
    if (D[5])
    {
        // SHIFT A 1 bit
        SHIFTER(A, Output, Cntr);
    }
}

int main()
{
    bool A[8] = { 0,0,0,0,1,1,1,1 }, B[8] = { 0,0,0,0,1,0,1,0 };
    
    bool* output = new bool[8];
    for (int i = 0; i < 8; i++)
        output[i] = 0;
    
    bool CarryFlag, F, Cntr, d0, d1, d2;
    
    return 0;
}
