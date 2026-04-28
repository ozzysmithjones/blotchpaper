#include <cstdio>
#include "standard.hpp"
#include "graphics.hpp"

int main() {
   window window;
   input input;

   while (window.update(input)) {
      if (input.is_key_pressed(key::space)) {
      }

      // Draw a set of sprites:
      {
         scoped_draw_commands scoped_draw_commands = window.start_scoped_draw_commands(1.0f, 1.0f, 1.0f);
         scoped_draw_commands.draw_sprite();
      }
   }
}
