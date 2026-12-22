// Component values for each pedal, read from Kit Rae's traced schematics of
// original Electro-Harmonix / Sovtek units (bigmuffpage.com). No clones.
#pragma once
struct PuffVersion {
    const char *name, *year, *trace;
    // stage 1 (input booster, Q4)
    double R2,C1,R14,R9,C10,R13,R22,C4;
    double R23;                       // sustain pot floor (pot = 100k linear)
    // stage 2 (first clipper, Q3)
    double C5,R19,R20,R17,C12,C6,R18,R21;
    // stage 3 (second clipper, Q2)
    double C13,R12,R16,R15,C11,C7,R11,R10;
    // tone stack (pot = 100k linear)
    double C9,R5,R8,C8;
    // stage 4 (recovery, Q1) and output (pot = 100k linear)
    double C3,R7,R3,R6,R4,C2;
    // semiconductors
    double hfe, diodeIs, diodeN;
    const char *transistor, *diode;
    int opamp = 0;                    // 1 = the 1978 IC circuit, values in kOp below
};
#define SI914 2.52e-9,1.752
#define K *1e3
#define U *1e-6
#define N *1e-9
#define P *1e-12
static const PuffVersion kVersions[] = {
{"PROTO TRIANGLE","1970","V1 66#5 perf board",
 36 K,1 U,100 K,470 K,500 P,39 K,120,.68 U, 1 K,
 .68 U,10 K,100 K,470 K,500 P,1 U,10 K,120,
 1 U,10 K,100 K,470 K,500 P,1 U,39 K,120,
 4 N,27 K,27 K,10 N, .68 U,470 K,100 K,10 K,2.2 K,.68 U, 150,SI914,"2N5133","1N914"},
{"TRIANGLE","1971","V1 67#1",
 33 K,.1 U,100 K,470 K,500 P,15 K,100,.1 U, 820,
 .1 U,8.2 K,100 K,470 K,500 P,.1 U,10 K,100,
 .1 U,8.2 K,100 K,470 K,500 P,.1 U,15 K,100,
 4 N,33 K,33 K,10 N, .1 U,390 K,100 K,12 K,2.7 K,.1 U, 150,SI914,"FS36999","1N914"},
{"RAM'S HEAD","1973","V2 '47'",
 33 K,.47 U,100 K,470 K,470 P,12 K,100,.47 U, 1.2 K,
 .47 U,7.5 K,100 K,470 K,470 P,.47 U,12 K,100,
 .047 U,7.5 K,100 K,470 K,470 P,.047 U,12 K,100,
 4 N,33 K,33 K,12 N, .47 U,470 K,100 K,12 K,2.7 K,.47 U, 150,SI914,"FS36999","1N914"},
{"VIOLET RAM","1973","V2 73#5 violet, 2nd version",
 39 K,.1 U,100 K,470 K,560 P,15 K,100,.1 U, 1 K,
 .1 U,8.2 K,100 K,470 K,560 P,.1 U,10 K,100,
 .1 U,8.2 K,100 K,470 K,560 P,.1 U,15 K,100,
 4 N,39 K,39 K,12 N, .1 U,390 K,100 K,10 K,2.7 K,.1 U, 150,SI914,"FS36999","1N914"},
{"OP-AMP","1978","1978 tone bypass IC circuit",
 0,0,0,0,0,0,0,0, 0, 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0, 0,0,0,0,0,0, 0,SI914,"4558 + 741","6X 1N914",1},
{"RED + BLACK","1979","V3 79#2",
 39 K,1 U,100 K,470 K,470 P,15 K,100,.1 U, 1 K,
 .1 U,8.2 K,100 K,470 K,470 P,1 U,15 K,100,
 .1 U,8.2 K,100 K,470 K,470 P,1 U,15 K,100,
 4 N,22 K,39 K,10 N, .1 U,390 K,100 K,10 K,2.2 K,1 U, 800,SI914,"MPSA18","1N914"},
{"CIVIL WAR","1991","V7 1st edition (Sovtek)",
 39 K,.1 U,100 K,470 K,430 P,12 K,390,.1 U, 1 K,
 .1 U,10 K,100 K,470 K,430 P,.047 U,12 K,390,
 .1 U,10 K,100 K,470 K,430 P,.047 U,12 K,390,
 3.9 N,22 K,20 K,10 N, .1 U,470 K,100 K,10 K,2.7 K,.1 U, 600,SI914,"KT3102E","1N914"},
{"GREEN RUSSIAN","1994","V7C tall font (Sovtek)",
 39 K,.1 U,100 K,470 K,500 P,12 K,390,.1 U, 1 K,
 .1 U,10 K,100 K,470 K,500 P,.047 U,12 K,390,
 .1 U,10 K,100 K,470 K,500 P,.047 U,12 K,390,
 3.9 N,22 K,20 K,10 N, .1 U,470 K,100 K,10 K,2.7 K,.1 U, 600,SI914,"UNMARKED","1N914"},
{"BLACK RUSSIAN","1998","V7C/V8 (Sovtek)",
 39 K,.1 U,100 K,470 K,470 P,12 K,390,.1 U, 1 K,
 .1 U,10 K,100 K,470 K,470 P,.047 U,12 K,390,
 .1 U,10 K,100 K,470 K,470 P,.047 U,12 K,390,
 3.9 N,22 K,20 K,10 N, .1 U,470 K,100 K,10 K,2.7 K,.1 U, 500,SI914,"547C/549C","1N914"},
{"NYC REISSUE","2000","V9, 3003 pcb",
 39 K,1 U,100 K,510 K,470 P,10 K,100,1 U, 1.8 K,
 1 U,10 K,100 K,470 K,470 P,1 U,10 K,390,
 1 U,10 K,100 K,470 K,470 P,1 U,10 K,390,
 3.9 N,22 K,22 K,10 N, 1 U,470 K,100 K,10 K,2 K,1 U, 450,1.0e-9,1.04,"2N5088","1N6263"},
};
// 1978 op-amp circuit. Stock values from the AionFX Corvus schematic (its gain mod NOT used),
// cross-checked against mirosol's tagboardeffects "Big Muff Pi '78 OpAmp" layout.
static const struct { double C1,R1,R2,R3,R4,C2,C3,R5,R6,C4,R8,C6,R9,C7,R10,C9,R12,C8,R11,C10,C11,R13,R14,R15; } kOp =
 { .15 U,56 K,330 K, 10 K,47 K,10 N,4.7 N,560 K,62 K,10 U, 47,1 U,8.2 K,330 P,470 K, .1 U,1.2 K,1 U,5.6 K,.12 U, .15 U,47 K,47 K,100 K };
#undef K
#undef U
#undef N
#undef P
static const int kNumVersions = sizeof(kVersions)/sizeof(kVersions[0]);
static const int kDefaultVersion = 9; // NYC
