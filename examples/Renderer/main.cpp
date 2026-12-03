#include <BLIB/Cameras.hpp>
#include <BLIB/Components.hpp>
#include <BLIB/Engine.hpp>
#include <BLIB/Objects.hpp>
#include <BLIB/Render.hpp>
#include <BLIB/Systems.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace
{
const std::vector<bl::rc::prim::Vertex3D> Vertices = {
    bl::rc::prim::Vertex3D{glm::vec3(-0.5f, -0.5f, 0.f), glm::vec2(0.0f, 1.f)},
    bl::rc::prim::Vertex3D{glm::vec3(0.5f, -0.5f, 0.f), glm::vec2(1.0f, 1.f)},
    bl::rc::prim::Vertex3D{glm::vec3(0.5f, 0.5f, 0.f), glm::vec2(1.0f, 0.f)},
    bl::rc::prim::Vertex3D{glm::vec3(-0.5f, 0.5f, 0.f), glm::vec2(0.0f, 0.f)},

    bl::rc::prim::Vertex3D{glm::vec3(1.f, 0.f, 0.5f), glm::vec2(0.0f, 0.f)},
    bl::rc::prim::Vertex3D{glm::vec3(1.f, 0.1f, -0.5f), glm::vec2(0.0f, 1.f)},
    bl::rc::prim::Vertex3D{glm::vec3(0.75f, 0.7f, 0.5f), glm::vec2(1.0f, 1.f)}
};
const std::vector<std::uint32_t> Indices = {0, 1, 2, 2, 3, 0, 4, 5, 6};
} // namespace

void exportTexture(bl::rc::tfr::TextureExport* te, std::string_view outfile, std::atomic_bool& inProgress) {
    te->wait();
    sf::Image result;
    te->copyImage(result);
    te->release();
    result.saveToFile(std::string(outfile));
    inProgress = false;
}

class DemoState
: public bl::engine::State
, bl::sig::Listener<sf::Event> {
public:
    DemoState()
    : State(bl::engine::StateMask::All)
    , fadeout(nullptr)
    , exportInProgress(false) {}

    virtual ~DemoState() = default;

    virtual const char* name() const override { return "DemoState"; }

    virtual void activate(bl::engine::Engine& engine) override {
        this->engine = &engine;
        renderer     = &engine.renderer();

        // load resources
        texture =
            engine.renderer()
                .texturePool()
                .getOrLoadTexture(engine.assets()
                                      .getAssetFromSourcePath<bl::asi::ImagePayload>("Resources/Textures/texture.png"));
        messageBoxTxtr = engine.renderer()
                             .texturePool()
                             .getOrLoadTexture(engine.assets()
                                                   .getAssetFromSourcePath<
                                                       bl::asi::ImagePayload>("Resources/Textures/messageBox.png"));
        font           = engine.assets().getAssetFromSourcePath<bl::asi::FontPayload>("Resources/Fonts/font.ttf");

        // get first observer and set background color
        bl::rc::Observer& p1 = engine.getPlayer().getRenderObserver();
        p1.setClearColor({0.f, 0.f, 1.f, 1.f});

        // create 2d scene and camera for observer 1
        auto             p1World = engine.getPlayer().enterWorld<bl::engine::BasicWorld<bl::rc::scene::Scene2D>>();
        bl::rc::SceneRef scene2d = p1World->scene();
        auto*            p1cam   = p1.setCamera<bl::cam::Camera2D>(sf::FloatRect{{0.f, 0.f}, {1920.f, 1080.f * 0.5f}});
        p1cam->setRotation(15.f);

        // create sprite in scene
        bl::ecs::Entity spriteEntity = p1World->createEntity();
        spritePosition               = engine.ecs().emplaceComponent<bl::com::Transform2D>(spriteEntity);
        bl::com::Sprite& scom =
            *engine.ecs().emplaceComponent<bl::com::Sprite>(spriteEntity, engine.renderer(), texture);
        bl::com::MaterialInstance& smat =
            *engine.ecs().emplaceComponent<bl::com::MaterialInstance>(spriteEntity, engine.renderer(), scom);
        scom.init(&smat);
        smat.setMaterial(engine.renderer().materialPool().getOrCreateFromTexture(texture));
        scom.addToScene(engine.ecs(), spriteEntity, scene2d, bl::rc::UpdateSpeed::Dynamic);
        spritePosition->setPosition({1920.f * 0.5f, 1080.f * 0.25f});
        spritePosition->setScale({100.f / texture->size().x, 100.f / texture->size().y});
        spritePosition->setOrigin(texture->size() * 0.5f);
        engine.ecs().emplaceComponent<bl::com::Velocity2D>(spriteEntity, glm::vec2{}, 180.f);

        // use SFML-like class to make another
        sprite.create(*p1World, texture);
        sprite.getTransform().setPosition({1920.f * 0.75f, 1080.f * 0.25f});
        sprite.scaleToSize({150.f, 150.f});
        sprite.getTransform().setOrigin(texture->size() * 0.5f);
        sprite.addToScene(scene2d, bl::rc::UpdateSpeed::Static);

        // create 3d scene for observer 2
        bl::rc::Observer& p2      = engine.addPlayer().getRenderObserver();
        auto              p2World = engine.getPlayer(1).enterWorld<bl::engine::BasicWorld<bl::rc::scene::Scene3D>>();
        bl::rc::SceneRef  scene   = p2World->scene();
        bl::rc::scene::Scene3D* scene3d = static_cast<bl::rc::scene::Scene3D*>(scene.get());
        scene3d->getLighting().setAmbientLightColor({1.f, 1.f, 1.f});

        //// create camera for observer 2
        p2.setClearColor({0.f, 1.f, 0.f, 1.f});
        bl::cam::Camera3D* player2Cam =
            p2.setCamera<bl::cam::Camera3D>(glm::vec3{0.f, 0.5f, 2.f}, glm::vec3{0.f, 0.f, 0.f}, 75.f);
        player2Cam->pushController<
            bl::cam::c3d::OrbiterController>(glm::vec3{0.f, 0.f, 0.f}, 4.f, glm::vec3{0.3f, 1.f, 0.1f}, 2.f, 4.f);
        player2Cam->addAffector<bl::cam::c3d::CameraShake>(0.1f, 7.f);

        //// create object in scene
        meshEntity = p2World->createEntity();
        engine.ecs().emplaceComponent<bl::com::Transform3D>(meshEntity);
        bl::com::BasicMesh*        mesh = engine.ecs().emplaceComponent<bl::com::BasicMesh>(meshEntity);
        bl::com::MaterialInstance* meshMaterial =
            engine.ecs().emplaceComponent<bl::com::MaterialInstance>(meshEntity, engine.renderer(), *mesh);
        meshMaterial->setMaterial(engine.renderer().materialPool().getOrCreateFromTexture(texture));
        mesh->init(meshMaterial);
        mesh->create(engine.renderer(), Vertices.size(), Indices.size());
        mesh->gpuBuffer.vertices() = Vertices;
        for (auto& v : mesh->gpuBuffer.vertices()) { v.texCoord = texture->convertCoord(v.texCoord); }
        mesh->gpuBuffer.indices() = Indices;
        bl::rc::prim::Vertex3D::computeTBN(
            mesh->gpuBuffer.vertices().data(),
            mesh->gpuBuffer.indices().data(),
            mesh->gpuBuffer.indices().size()
        );
        mesh->gpuBuffer.queueTransfer(bl::rc::tfr::Transferable::SyncRequirement::Immediate);
        mesh->addToScene(engine.ecs(), meshEntity, scene, bl::rc::UpdateSpeed::Static);

        //// create overlay and add sprite for observer 2
        bl::rc::Overlay* overlay = p2.getOrCreateSceneOverlay();
        messageBox.create(*p2World, messageBoxTxtr);
        messageBox.getTransform().setOrigin(messageBox.getTexture()->size() * 0.5f);
        messageBox.getOverlayScaler().scaleToHeightPercent(0.3f);
        messageBox.getOverlayScaler().positionInParentSpace({0.5f, 0.85f});
        messageBox.setScissorToSelf();
        messageBox.addToScene(overlay, bl::rc::UpdateSpeed::Static);

        //// add text to overlay
        text.create(*p2World, font, "Text can now be", 64);
        text.addSection("rendered.", 64, {0.f, 0.8f, 0.6f, 1.f}, sf::Text::Italic);
        text.addSection("What a great time to be alive. I wonder if this will wrap properly.", 64);
        text.getOverlayScaler().positionInParentSpace({0.02f, 0.05f});
        text.getOverlayScaler().scaleToHeightRatio(64.f, 0.19f);
        text.wordWrapToParent(0.9f);
        text.setParent(messageBox);
        text.addToScene(overlay, bl::rc::UpdateSpeed::Static);

        //// sanity check children
        sprite2.create(*p2World, texture);
        sprite2.getOverlayScaler().positionInParentSpace({0.95f, 0.9f});
        sprite2.getOverlayScaler().scaleToHeightPercent(0.1f);
        sprite2.getTransform().setOrigin(texture->size() * 0.5f);
        sprite2.setParent(messageBox);
        sprite2.addToScene(overlay, bl::rc::UpdateSpeed::Static);

        //// setup render texture
        renderTexture        = engine.renderer().createRenderTexture({128, 128});
        bl::rc::SceneRef rto = engine.renderer().scenePool().allocateScene<bl::rc::scene::Scene2D>();
        renderTexture->pushScene(rto);
        renderTexture->setCamera<bl::cam::Camera2D>(sf::FloatRect{{0.f, 0.f}, {1.f, 1.f}});
        renderTexture->setClearColor({0.f, 0.0f, 0.7f, 0.4f});

        renderTextureInnerSprite.create(*p2World, texture);
        renderTextureInnerSprite.getTransform().setScale(
            {1.f / renderTextureInnerSprite.getLocalSize().x, 1.f / renderTextureInnerSprite.getLocalSize().y}
        );
        renderTextureInnerSprite.getTransform().setPosition({0.f, 0.f});
        renderTextureInnerSprite.addToScene(rto, bl::rc::UpdateSpeed::Static);

        renderTextureOuterSprite.create(*p2World, renderTexture->getTexture());
        renderTextureOuterSprite.getOverlayScaler().scaleToHeightPercent(0.15f);
        renderTextureOuterSprite.getOverlayScaler().positionInParentSpace({0.05f, 0.1f});
        renderTextureOuterSprite.addToScene(overlay, bl::rc::UpdateSpeed::Static);

        //// setup another render texture that renders our 2d scene
        renderTextureNested = engine.renderer().createRenderTexture({200, 200});
        renderTextureNested->pushScene(scene2d);
        renderTextureNested->setClearColor({0.f, 0.f, 1.f, 1.f});
        renderTextureNested
            ->setCamera<bl::cam::Camera2D>(glm::vec2(1920.f * 0.5f, 1080.f * 0.25f), glm::vec2(1200.f, 1200.f));
        renderTextureNestedSprite.create(*p2World, renderTextureNested->getTexture());
        renderTextureNestedSprite.getOverlayScaler().scaleToHeightPercent(0.4f);
        renderTextureNestedSprite.getOverlayScaler().positionInParentSpace({0.8f, 0.2f});
        renderTextureNestedSprite.addToScene(overlay, bl::rc::UpdateSpeed::Static);

        // subscribe to window events
        subscribe(engine.getSignalChannel());
    }

    virtual void deactivate(bl::engine::Engine& engine) override {
        unsubscribe();
        texture.release();
        engine.renderer().texturePool().releaseUnused();
        engine.getPlayer().leaveWorld();
        engine.removePlayer(1);
        engine.ecs().destroyAllEntities();
    }

    virtual void update(bl::engine::Engine&, float, float) override {}

private:
    bl::engine::Engine*                    engine;
    bl::rc::Renderer*                      renderer;
    bl::obj::o2d::Sprite                   sprite;
    bl::obj::o2d::Sprite                   sprite2;
    bl::obj::o2d::Sprite                   messageBox;
    bl::com::Transform2D*                  spritePosition;
    bl::ecs::Entity                        meshEntity;
    bl::rc::res::TextureRef                texture;
    bl::rc::res::TextureRef                messageBoxTxtr;
    bl::as::TypedRef<bl::asi::FontPayload> font;
    bl::obj::o2d::Text                     text;
    bl::rc::vk::RenderTexture::Handle      renderTexture;
    bl::obj::o2d::Sprite                   renderTextureInnerSprite;
    bl::obj::o2d::Sprite                   renderTextureOuterSprite;
    bl::rc::rgi::FadeEffectTask*           fadeout;
    bl::rc::vk::RenderTexture::Handle      renderTextureNested;
    bl::obj::o2d::Sprite                   renderTextureNestedSprite;
    std::atomic_bool                       exportInProgress;

    virtual void process(const sf::Event& event) override {
        if (event.is<sf::Event::KeyPressed>()) {
            const sf::Event::KeyPressed& kp = *event.getIf<sf::Event::KeyPressed>();
            switch (kp.code) {
            case sf::Keyboard::Key::Z:
                renderer->setSplitscreenDirection(bl::rc::Renderer::SplitscreenDirection::LeftAndRight);
                break;
            case sf::Keyboard::Key::X:
                renderer->setSplitscreenDirection(bl::rc::Renderer::SplitscreenDirection::TopAndBottom);
                break;

            case sf::Keyboard::Key::Up:
                spritePosition->move({0.f, -10.f});
                break;
            case sf::Keyboard::Key::Right:
                spritePosition->move({10.f, 0.f});
                break;
            case sf::Keyboard::Key::Down:
                spritePosition->move({0.f, 10.f});
                break;
            case sf::Keyboard::Key::Left:
                spritePosition->move({-10.f, 0.f});
                break;

            case sf::Keyboard::Key::F:
                fadeout = renderer->getObserver(0).getRenderGraph().putUniqueTask<bl::rc::rgi::FadeEffectTask>(2.f);
                fadeout->fadeTo(2.f, 0.f);
                break;
            case sf::Keyboard::Key::G:
                fadeout =
                    renderer->getObserver(0).getRenderGraph().putUniqueTask<bl::rc::rgi::FadeEffectTask>(2.f, 0.f, 1.f);
                fadeout->fadeTo(2.f, 1.f);
                break;
            case sf::Keyboard::Key::C:
                renderer->getObserver(0).getRenderGraph().removeTask<bl::rc::rgi::FadeEffectTask>();
                fadeout = nullptr;
                break;

            case sf::Keyboard::Key::S:
            case sf::Keyboard::Key::T:
                if (!exportInProgress) {
                    exportInProgress                     = true;
                    const bool                  isScreen = kp.code == sf::Keyboard::Key::S;
                    bl::rc::tfr::TextureExport* te =
                        isScreen ? renderer->textureExporter().exportSwapImage() :
                                   renderer->textureExporter().exportTexture(renderTexture->getTexture());
                    engine->slowTaskThreadpool().queueTask([this, te, isScreen]() {
                        exportTexture(
                            te,
                            isScreen ? "exportedScreen.png" : "exportedRenderTexture.png",
                            exportInProgress
                        );
                    });
                }
                break;
            }
        }
        else if (event.is<sf::Event::MouseButtonPressed>()) {
            const sf::Event::MouseButtonPressed& mbp = *event.getIf<sf::Event::MouseButtonPressed>();
            const glm::vec2                      mpos(mbp.position.x, mbp.position.y);
            const auto                           ir = text.findCharacterAtWindowPosition(mpos);
            if (ir.found) {
                BL_LOG_INFO
                    << "Clicked: ("
                    << ir.sectionIndex
                    << ", "
                    << ir.characterIndex
                    << ") => '"
                    << static_cast<char>(text.getSection(ir.sectionIndex).getWordWrappedString()[ir.characterIndex])
                    << "'";
            }
            else { BL_LOG_INFO << "Did not click text"; }
        }
        else if (event.is<sf::Event::MouseWheelScrolled>()) {
            const sf::Event::MouseWheelScrolled& mwsc = *event.getIf<sf::Event::MouseWheelScrolled>();
            if (mwsc.delta < 0.f) { engine->setTimeScale(engine->getTimeScale() * 0.9f); }
            else { engine->setTimeScale(engine->getTimeScale() * 1.1f); }
            BL_LOG_INFO << "Scaling time: " << engine->getTimeScale();
        }
    }
};

int main() {
    bl::cam::OverlayCamera::setOverlayCoordinateSpace(1920.f * 0.5f, 1080.f * 0.5f * 0.5f);

    const bl::engine::Settings engineSettings =
        bl::engine::Settings()
            .withRenderer(
                bl::rc::CreationSettings().withWindowSettings(
                    bl::rc::WindowSettings()
                        .withVideoMode(sf::VideoMode({1920, 1080}, 32))
                        .withStyle(sf::Style::Close | sf::Style::Titlebar | sf::Style::Resize)
                        .withTitle("Renderer Demo")
                        .withIcon("vulkan.png")
                        .withLetterBoxOnResize(true)
                )
            )
            .withLogFps(true);
    bl::engine::Engine engine(engineSettings);

    engine.run(std::make_shared<DemoState>());

    return 0;
}
