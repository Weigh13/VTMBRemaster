#pragma once

// What a thread is for, told to the system by the thread itself. Only the
// Switch listens: its scheduler gives a core to the most urgent thread and
// shares it out in 10 ms turns among the least urgent, where every thread
// starts. The main thread waits for the render thread and the workers within
// a frame, so sharing their cores with a sound file being decoded cost it
// whole turns. Elsewhere this does nothing.

namespace openbl::core {

enum class ThreadRole {
    Audio,  // The mixer's: short, and never late.
    Render, // The render thread.
    Worker, // JobPool's; `index` spreads them over the cores.
};
void set_thread_role(ThreadRole role, unsigned index = 0);

} // namespace openbl::core
