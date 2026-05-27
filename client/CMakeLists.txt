cmake_minimum_required(VERSION 3.21)

project(remote_client_masked_renderer VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Network Qml Quick ShaderTools)

qt_standard_project_setup(REQUIRES 6.2)

qt_add_executable(masked_renderer_demo
    app/main.cpp
    core/remote_window_model.cpp
    core/remote_window_model.h
    core/remote_window_visual.h
    core/scene_snapshot.h
    core/transient_visual_state.h
    core/video_frame.h
    demo/fake_frame_provider.cpp
    demo/fake_frame_provider.h
    demo/fake_scene_source.cpp
    demo/fake_scene_source.h
    demo/fake_video_source.cpp
    demo/fake_video_source.h
    platform/platform_input_region.cpp
    platform/platform_input_region.h
    protocol/message_codec.cpp
    protocol/message_codec.h
    protocol/messages.cpp
    protocol/messages.h
    scene/remote_scene_model.cpp
    scene/remote_scene_model.h
    scene/render_coordinator.cpp
    scene/render_coordinator.h
    selection/app_switcher_model.cpp
    selection/app_switcher_model.h
    transport/local_control_client.cpp
    transport/local_control_client.h
)

qt_add_qml_module(masked_renderer_demo
    URI RemoteClient
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/MaskedRenderer.qml
)

qt_add_shaders(masked_renderer_demo "remoteclient_shaders"
    PREFIX "/shaders"
    BASE "rendering/shaders"
    FILES
        rendering/shaders/roundedmask.frag
)

target_include_directories(masked_renderer_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(masked_renderer_demo PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
)

qt_add_executable(masked_renderer_server_demo
    ../server_demo/main.cpp
    core/remote_window_visual.h
    core/scene_snapshot.h
    protocol/message_codec.cpp
    protocol/message_codec.h
    protocol/messages.cpp
    protocol/messages.h
)

target_include_directories(masked_renderer_server_demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(masked_renderer_server_demo PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Network
)

qt_add_executable(masked_renderer_protocol_smoke
    ../server_demo/smoke_client.cpp
    core/remote_window_visual.h
    core/scene_snapshot.h
    protocol/message_codec.cpp
    protocol/message_codec.h
    protocol/messages.cpp
    protocol/messages.h
)

target_include_directories(masked_renderer_protocol_smoke PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(masked_renderer_protocol_smoke PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Network
)

if(UNIX AND NOT APPLE)
    find_package(X11 REQUIRED COMPONENTS Xfixes)
    target_compile_definitions(masked_renderer_demo PRIVATE REMOTECLIENT_X11_INPUT_REGION)
    target_link_libraries(masked_renderer_demo PRIVATE X11::X11 X11::Xfixes)
endif()
