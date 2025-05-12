kdeconnect_add_plugin(kdeconnect_webcam SOURCES webcamplugin.cpp)

target_link_libraries(kdeconnect_webcam
    Qt::DBus
    kdeconnectcore
    kdeconnectinterfaces
    KF6::Notifications
    KF6PulseAudioQt
    KF6::I18n
)
