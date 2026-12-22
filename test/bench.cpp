#include "../dsp/Engine.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <vector>
// bench ver toneByp sus tone vol amp freq  -> writes out samples (last 20 ms @192k) + timing
int main(int c,char**a){ static Engine e; int v=atoi(a[1]); double fs=192000;
 e.configure(v,atoi(a[2]),fs,atof(a[3]),atof(a[4]),atof(a[5])); double A=atof(a[6]),f=atof(a[7]);
 fprintf(stderr,"bias");
 int n=fs*1.0; std::vector<double> o(n); auto t=std::chrono::steady_clock::now();
 for(int i=0;i<n;i++) o[i]=e.tick(A*sin(2*M_PI*f*i/fs));
 double el=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count(); fprintf(stderr," cpu %.1f%%\n",el*100);
 for(int i=n-fs*.02;i<n;i++) printf("%.7f\n",o[i]); }
