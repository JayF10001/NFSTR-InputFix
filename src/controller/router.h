#pragma once

namespace Game { struct Image; }

namespace Input::Controller {
bool Install(const Game::Image& image) noexcept;
} // namespace Input::Controller
