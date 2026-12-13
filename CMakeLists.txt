# 此配置源自 Cocos2d-x 工程模板，原始版权及许可全文保存在 LICENSE.cocos-template.txt。
# 复制或分发本配置时，请一并保留随附的原始许可文件。
# 合并 A 的角色、地图、场景及编译修复，并加入 B 的菜谱识别代码。

# 模板声明的最低 CMake 版本；本机使用 CMake 4.x 时仍沿用之前的策略兼容参数。
cmake_minimum_required(VERSION 3.6)

# 解决方案中的游戏项目名称，也是生成的程序名称。
set(APP_NAME KitchenGame)

project(${APP_NAME})

# 引擎目录位于工程根目录的 cocos2d 子文件夹。
set(COCOS2DX_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cocos2d)
set(CMAKE_MODULE_PATH ${COCOS2DX_ROOT_PATH}/cmake/Modules/)

# 载入 Cocos2d-x 的构建规则，然后把引擎作为子项目加入。
include(CocosBuildSet)
add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos ${ENGINE_BINARY_PATH}/cocos/core)

# 分别记录游戏源文件、头文件和资源目录。
set(GAME_SOURCE)
set(GAME_HEADER)

# Resources 存放地图、图片、字体等资源，运行时需要复制到程序目录。
set(GAME_RES_FOLDER
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
    )
if(APPLE OR WINDOWS)
    cocos_mark_multi_resources(common_res_files RES_TO "Resources" FOLDERS ${GAME_RES_FOLDER})
endif()

# 下面列出游戏代码；新增 .cpp 必须加入源文件列表，头文件列表方便在 VS 中查看。
# 同时编译 A 的场景功能与 B 的菜谱识别功能。
list(APPEND GAME_SOURCE
    Classes/AppDelegate.cpp
     Classes/HelloWorldScene.cpp
     Classes/player/Player.cpp
     Classes/world/KitchenLayout.cpp
     Classes/scene/KitchenScene.cpp
     Classes/cooking/RecipeBook.cpp
     Classes/ui/MenuScene.cpp
     Classes/ui/GlobeSelector.cpp
     Classes/ui/PauseLayer.cpp
     Classes/order/LevelConfig.cpp
     Classes/order/Order.cpp
     Classes/order/OrderManager.cpp
     Classes/order/RoundController.cpp
     Classes/order/OrdersHUD.cpp
     Classes/order/ResultLayer.cpp
     Classes/cooking/Station.cpp
     Classes/cooking/KitchenSystem.cpp
     Classes/order/BackendHost.cpp
     Classes/cooking/CookingProgressView.cpp
     )
list(APPEND GAME_HEADER
     Classes/AppDelegate.h
     Classes/HelloWorldScene.h
     Classes/player/Player.h
     Classes/world/KitchenLayout.h
     Classes/scene/KitchenScene.h
     Classes/common/KitchenContracts.h
     Classes/common/KitchenBridge.h
     Classes/common/RecipeDefinitions.h # 菜谱函数在头文件内定义，不需要对应的 .cpp。
     Classes/ui/MenuScene.h
     Classes/ui/GlobeSelector.h
     Classes/ui/PauseLayer.h
     Classes/order/LevelConfig.h
     Classes/order/Order.h
     Classes/order/OrderManager.h
     Classes/order/RoundController.h
     Classes/order/OrdersHUD.h
     Classes/order/ResultLayer.h
     Classes/cooking/RecipeBook.h
     Classes/cooking/Station.h
     Classes/cooking/KitchenSystem.h
     Classes/order/BackendHost.h
     Classes/scene/PlateStackView.h
     Classes/scene/IngredientSprites.h
     Classes/cooking/CookingProgressView.h
     )

# 下面按目标平台补充程序入口和平台专用文件。
if(ANDROID)
    # Android 使用共享库，名称需要与 AndroidManifest.xml 的配置一致。
    set(APP_NAME MyGame)
    list(APPEND GAME_SOURCE
         proj.android/app/jni/hellocpp/main.cpp
         )
elseif(LINUX)
    list(APPEND GAME_SOURCE
         proj.linux/main.cpp
         )
elseif(WINDOWS)
    list(APPEND GAME_HEADER
         proj.win32/main.h
         proj.win32/resource.h
         )
    list(APPEND GAME_SOURCE
         proj.win32/main.cpp
         proj.win32/game.rc
         ${common_res_files}
         )
elseif(APPLE)
    if(IOS)
        list(APPEND GAME_HEADER
             proj.ios_mac/ios/AppController.h
             proj.ios_mac/ios/RootViewController.h
             )
        set(APP_UI_RES
            proj.ios_mac/ios/LaunchScreen.storyboard
            proj.ios_mac/ios/LaunchScreenBackground.png
            proj.ios_mac/ios/Images.xcassets
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/ios/main.m
             proj.ios_mac/ios/AppController.mm
             proj.ios_mac/ios/RootViewController.mm
             proj.ios_mac/ios/Prefix.pch
             ${APP_UI_RES}
             )
    elseif(MACOSX)
        set(APP_UI_RES
            proj.ios_mac/mac/Icon.icns
            proj.ios_mac/mac/Info.plist
            )
        list(APPEND GAME_SOURCE
             proj.ios_mac/mac/main.cpp
             proj.ios_mac/mac/Prefix.pch
             ${APP_UI_RES}
             )
    endif()
    list(APPEND GAME_SOURCE ${common_res_files})
endif()

# 汇总代码文件，并按平台创建可执行程序或共享库。
set(all_code_files
    ${GAME_HEADER}
    ${GAME_SOURCE}
    )
if(NOT ANDROID)
    add_executable(${APP_NAME} ${all_code_files})
else()
    add_library(${APP_NAME} SHARED ${all_code_files})
    add_subdirectory(${COCOS2DX_ROOT_PATH}/cocos/platform/android ${ENGINE_BINARY_PATH}/cocos/platform)
    target_link_libraries(${APP_NAME} -Wl,--whole-archive cpp_android_spec -Wl,--no-whole-archive)
endif()

# 把游戏与 cocos2d 引擎库链接。
target_link_libraries(${APP_NAME} cocos2d)

if(MSVC)
    # 让 MSVC 按 UTF-8 读取源码，并将普通字符串编码为 UTF-8。
    target_compile_options(${APP_NAME} PRIVATE /utf-8)

    foreach(game_cpp IN ITEMS
            Classes/AppDelegate.cpp
            Classes/HelloWorldScene.cpp
            Classes/player/Player.cpp
            Classes/world/KitchenLayout.cpp
            Classes/scene/KitchenScene.cpp
            Classes/ui/MenuScene.cpp
            Classes/ui/GlobeSelector.cpp
            Classes/ui/PauseLayer.cpp
            Classes/order/LevelConfig.cpp
            Classes/order/Order.cpp
            Classes/order/OrderManager.cpp
            Classes/order/RoundController.cpp
            Classes/order/OrdersHUD.cpp
            Classes/order/ResultLayer.cpp
            Classes/cooking/RecipeBook.cpp
            Classes/cooking/Station.cpp
            Classes/cooking/KitchenSystem.cpp
            Classes/order/BackendHost.cpp
            Classes/cooking/CookingProgressView.cpp
            proj.win32/main.cpp)

        get_filename_component(game_cpp_name "${game_cpp}" NAME)

        set_source_files_properties("${game_cpp}" PROPERTIES
            VS_SETTINGS "ObjectFileName=$(IntDir)${game_cpp_name}.obj")
    endforeach()
endif()

# 把 Classes 加入头文件搜索路径，使 common/KitchenContracts.h 这类引用能够找到文件。
target_include_directories(${APP_NAME}
        PRIVATE Classes
        PRIVATE ${COCOS2DX_ROOT_PATH}/cocos/audio/include/
)

# 配置游戏资源、Apple 应用信息和 Windows 运行时依赖。
setup_cocos_app_config(${APP_NAME})
if(APPLE)
    set_target_properties(${APP_NAME} PROPERTIES RESOURCE "${APP_UI_RES}")
    if(MACOSX)
        set_target_properties(${APP_NAME} PROPERTIES
                              MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/mac/Info.plist"
                              )
    elseif(IOS)
        cocos_pak_xcode(${APP_NAME} INFO_PLIST "iOSBundleInfo.plist.in")
        set_xcode_property(${APP_NAME} ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
        set_xcode_property(${APP_NAME} DEVELOPMENT_TEAM "")
        set_xcode_property(${APP_NAME} CODE_SIGN_IDENTITY "iPhone Developer")
    endif()
elseif(WINDOWS)
    cocos_copy_target_dll(${APP_NAME})
endif()

# 桌面版本将 Resources 复制到生成程序旁边，修改资源后应重新生成。
if(LINUX OR WINDOWS)
    set(APP_RES_DIR "$<TARGET_FILE_DIR:${APP_NAME}>/Resources")
    cocos_copy_target_res(${APP_NAME} COPY_TO ${APP_RES_DIR} FOLDERS ${GAME_RES_FOLDER})
endif()