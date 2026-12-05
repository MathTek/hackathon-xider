#include "scenes/gallery/GalleryPages.hpp"

#include <guillaume/theme.hpp>

#include <guillaume/entities/mesh.hpp>

namespace app::scenes::gallery
{
	namespace entities = guillaume::entities;
	namespace theme	   = guillaume::theme;

	using guillaume::SchemeColorRole;

	void HackathonPage::onEnter(void)
	{
		beginPage("La page du hackathon");

		auto row = beginRow();
		entities::Mesh::Builder meshBuilder(getComponentRegistry(), *row);
		// No texture: the engine draws an untextured model flat, which
		// shows its silhouette on the light page.
		auto rectangle = meshBuilder.makeMesh(row, "rectangle.obj", "");
		rectangle->setFitSize(160.0f);
		endRow(row, "Mesh", { rectangle });

		endPage<DrawerPage, ThemePage>();
	}

}	 // namespace app::scenes::gallery
