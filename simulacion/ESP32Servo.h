#pragma once
extern int anguloServo;
struct Servo { void setPeriodHertz(int) {} void attach(int, int, int) {} void write(int a) { anguloServo = a; } };
