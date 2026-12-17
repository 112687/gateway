add_executable(tcp_server tcp_server.cc)
target_link_libraries(tcp_server PRIVATE
    app_tcp_server
)
add_executable(tcp_client tcp_client.cc)
target_link_libraries(tcp_client PRIVATE
    app_tcp_client
)