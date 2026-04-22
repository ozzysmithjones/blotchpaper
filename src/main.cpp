#include <cstdio>
#include "standard.hpp"
#include "graphics.hpp"

int main() {
   static_array<bool, 100> bools;
   for (auto index : bools.indices()) {
      bools[index] = true;
   }

   /*
   window window;
   while (window.is_open()) {

      // Draw a set of sprites:
      {
         scoped_draw_commands scoped_draw_commands = window.start_scoped_draw_commands(1.0f, 1.0f, 1.0f);
         scoped_draw_commands.draw_sprite();
      }
   }
   */
}
