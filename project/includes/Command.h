#pragma once

namespace vkr
{
	class Command
	{
	public:
		Command() = default;
		virtual ~Command() = default;

		Command(const Command& other) = delete;
		Command(Command&& other) = delete;
		Command& operator=(const Command& other) = delete;
		Command& operator=(Command&& other) = delete;

		virtual void Execute() = 0;

	};

	class MouseCommand
	{
	public:
		MouseCommand() = default;
		virtual ~MouseCommand() = default;

		MouseCommand(const MouseCommand& other) = delete;
		MouseCommand(MouseCommand&& other) = delete;
		MouseCommand& operator=(const MouseCommand& other) = delete;
		MouseCommand& operator=(MouseCommand&& other) = delete;

		virtual void Execute(double xPos, double yPos) = 0;
	};
}