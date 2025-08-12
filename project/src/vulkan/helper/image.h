#pragma once

namespace QVR
{
	namespace helper
	{
		enum class ImageType
		{
			Color,
			Depth,
			CubeMap,
			SwapChainImage,
			StorageImage,
			TransferSourceImage,
			TransferDestinationImage
		};
		enum class ImageUsageFlags
		{
			ColorAttachment = 1 << 0,
			DepthStencilAttachment = 1 << 1,
			Sampled = 1 << 2,
			Storage = 1 << 3,
			TransferSource = 1 << 4,
			TransferDestination = 1 << 5
		};

		class Image final
		{
			
		};
	}
}