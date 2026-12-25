#pragma once
// One observation: a line, and a failure where it did not hold (main.cpp).
void check(bool held, const char* what);

void objects_and_exceptions();     // shared.cpp: a program and two libraries
void plugins();                    // opened.cpp: what is opened while it runs
void replaced_in_use();            // opened.cpp: a plugin's file, a thousand times
