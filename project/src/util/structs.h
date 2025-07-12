#pragma once
#include <functional>

namespace QVR
{
	namespace util
	{
		struct vector2i
		{
			int x;
			int y;
		};

        struct DeletionQueue
		{

            void push(std::function<void()>&& fn)
        	{
                functions.push_back(std::move(fn));
            }

            // cleanup in reverse order
            void flush()
        	{
                for (auto it = functions.rbegin(); it != functions.rend(); ++it) 
                {
                    (*it)();
                }
                functions.clear();
            }

        private:
            std::vector<std::function<void()>> functions;
        };
	}
}
