#pragma once
#include "SDL3/SDL_gpu.h"
#include "SDL3/SDL_keycode.h"
#include "SDL3/SDL_oldnames.h"
#include "SDL3/SDL_scancode.h"
#include <concepts>
struct sprite;
class window;
class input;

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

constexpr std::size_t max_keys = 256;

enum class key : uint32_t {
   a = SDLK_A,
   b = SDLK_B,
   c = SDLK_C,
   d = SDLK_D,
   e = SDLK_E,
   f = SDLK_F,
   g = SDLK_G,
   h = SDLK_H,
   i = SDLK_I,
   j = SDLK_J,
   k = SDLK_K,
   l = SDLK_L,
   m = SDLK_M,
   n = SDLK_N,
   o = SDLK_O,
   p = SDLK_P,
   q = SDLK_Q,
   r = SDLK_R,
   s = SDLK_S,
   t = SDLK_T,
   u = SDLK_U,
   v = SDLK_V,
   w = SDLK_W,
   x = SDLK_X,
   y = SDLK_Y,
   z = SDLK_Z,
   num_0 = SDLK_0,
   num_1 = SDLK_1,
   num_2 = SDLK_2,
   num_3 = SDLK_3,
   num_4 = SDLK_4,
   num_5 = SDLK_5,
   num_6 = SDLK_6,
   num_7 = SDLK_7,
   num_8 = SDLK_8,
   num_9 = SDLK_9,
   exclamation_mark = SDLK_EXCLAIM,
   apostrophe = SDLK_APOSTROPHE,
   period = SDLK_PERIOD,
   comma = SDLK_COMMA,
   colon = SDLK_COLON,
   semicolon = SDLK_SEMICOLON,
   open_brace = SDLK_LEFTBRACE,
   close_brace = SDLK_RIGHTBRACE,
   open_paren = SDLK_LEFTPAREN,
   close_paren = SDLK_RIGHTPAREN,
   open_bracket = SDLK_LEFTBRACKET,
   close_bracket = SDLK_RIGHTBRACKET,
   space = SDLK_SPACE,
   enter = SDLK_RETURN,
   backspace = SDLK_BACKSPACE,
   up = SDLK_UP, 
   left = SDLK_LEFT, 
   right = SDLK_RIGHT,
   down = SDLK_DOWN,

   //TODO: maybe add more keys as needed.
};

class input {
   public:
      [[nodiscard]] bool is_key_released(key k) const;
      [[nodiscard]] bool is_key_pressed(key k) const;
   private:
      // Inpu only set from window::update()
      static_array<uint64_t, max_keys / 64> m_keys_pressed{};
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

      [[nodiscard]] bool update(input& out_input) const;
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

      graphics_state m_state = graphics_state::uninitialized;
      SDL_Window* m_window = nullptr;
      SDL_GPUDevice* m_gpu_device = nullptr;
      SDL_GPUGraphicsPipeline* m_sprite_pipeline = nullptr;

      SDL_GPUTexture* m_sprite_sheet = nullptr;
      SDL_GPUBuffer* m_sprite_buffer = nullptr;
      SDL_GPUTransferBuffer* m_sprite_transfer_buffer = nullptr;
      SDL_GPUSampler* m_sampler = nullptr;
      matrix m_projection_matrix{};

      friend class scoped_draw_commands;
   
