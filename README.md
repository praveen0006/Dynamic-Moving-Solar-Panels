# Dynamic Moving Solar Panels

## Overview
The **Solar Shade-Escape System** is an automated dual-axis motorized mount designed to maintain optimal sunlight exposure by actively moving solar panels out of shadows. When the sunlight drops below a preset threshold, the system initiates a scanning sequence across four directions (Right, Left, Back, Straight) to find the brightest available spot, significantly improving solar energy generation efficiency.

## Features
*   **Dual-Motor Active Scanning:** Uses two stepper motors for an intelligent 2D scan across the X and Y axes.
*   **Responsive Adaptation:** Halts the scanning sequence immediately upon detecting optimal sunlight.
*   **Best-Position Fallback:** Remembers the position with the highest voltage during a scan and moves the panel back to that optimal spot if true sunlight isn't found.
*   **Shadow Day Mode:** Conserves power by going into "sleep mode" if no usable light is found on overcast days or at night.

## Hardware Configuration
*   **Microcontroller:** Arduino (e.g., Uno, Mega, Nano)
*   **Motors:** 2x Stepper motors with standard stepper drivers.
    *   **Axis 1 (Rod/Left-Right):** Motor 2 (PUL=2, DIR=4, ENA=6) - Base scan.
    *   **Axis 2 (Conveyor/Back-Straight):** Motor 1 (PUL=3, DIR=5, ENA=7) - Double-speed scan.
*   **Sensors:** An analog voltage reader from the solar panel connected to Pin `A0`.

## Repository Contents
- `solarcode.ino`: The primary Arduino C++ code file for the tracking logic.
- [`patent.pdf`](./patent.pdf): Official design patent documentation for the mechanical and conceptual system.
- [`Solar Demo.mp4`](./Solar%20Demo.mp4): A full video demonstration of the physical prototype successfully avoiding shade.
