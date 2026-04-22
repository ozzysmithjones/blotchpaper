#pragma once

#include "SDL3/SDL_gpu.h"
#include <concepts>
struct sprite;
class window;

class scoped_draw_commands {
   public:
      ~scoped_draw_commands();
      scoped_draw_commands& draw_sprite();
   private:
      explicit inline scoped_draw_commands(window& graphics, sprite* sprites, std::ptrdiff_t capacity) : graphics(graphics), sprites(sprites), sprite_count(0), sprite_capacity(capacity) {}
      window& graphics;
      sprite* sprites;
      std::ptrdiff_t sprite_count;
      std::ptrdiff_t sprite_capacity;

      friend class window;
};

class window {
   public:
      window();
      window(window&&) noexcept;
      window& operator=(window&&) noexcept;
      window(const window&) = delete;
      window& operator=(const window&) = delete;
      ~window();

      bool update() const;
      scoped_draw_commands start_scoped_draw_commands(float r, float g, float b);

   private:

      struct matrix {
         alignas(16) float values[4][4];
      };

      enum class graphics_state {
         // If the graphics fails to be constructed successfully, then all proceeding draw commands will be ignored
         // is_open() will also return false, meaning that the application has already closed.
         uninitialized,

         // The application is idle and ready to initiate draw commands.
         idle,

         // The application is in the middle of processing draw commands, and no more draw commands can be started until the
         // current commands have finished (almost unnecessary level of safety, but just in case).
         recording_draw_commands,
      };

      graphics_state state;
      SDL_Window* window_handle;
      SDL_GPUDevice* gpu_device;

      SDL_GPUTexture* sprite_sheet;
      SDL_GPUBuffer* sprite_buffer;
      SDL_GPUTransferBuffer* sprite_transfer_buffer;
      SDL_GPUSampler* sampler;
      matrix projection_matrix;

      friend class scoped_draw_commands;
   };
