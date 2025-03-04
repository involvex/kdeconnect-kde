if(NOT WIN32)
   set(kdeconnect_location_SRCS
        locationplugin.cpp
        socketworker.cpp
   )
endif()

kdeconnect_add_plugin(kdeconnect_location SOURCES  ${kdeconnect_location_SRCS})

if(NOT WIN32)
   target_link_libraries(kdeconnect_location Qt::DBus kdeconnectcore kdeconnectinterfaces KF6::I18n)
endif()
