function(studio_enable_flac_threads source binary)
    # libFLAC 1.5.0 上游直接呼叫 pthread_create。建立執行緒失敗時，
    # 必須在增加執行緒計數之前結束，才能由既有 finish 路徑回收已啟動的工作者。
    set(original "${source}/src/libFLAC/stream_encoder.c")
    set(patched "${binary}/studio/stream_encoder.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")
    file(READ "${original}" contents)
    set(before [=[
			pthread_create(&encoder->private_->thread[encoder->private_->next_thread],
					NULL, process_frame_thread_, encoder);
]=])
    set(after [=[
			if (pthread_create(&encoder->private_->thread[encoder->private_->next_thread],
					NULL, process_frame_thread_, encoder) != 0) {
				encoder->protected_->state = FLAC__STREAM_ENCODER_MEMORY_ALLOCATION_ERROR;
				return false;
			}
]=])
    string(FIND "${contents}" "${before}" index)
    if(index EQUAL -1)
        message(FATAL_ERROR "Unable to apply the libFLAC 1.5.0 Windows thread creation guard.")
    endif()
    string(REPLACE "${before}" "${after}" contents "${contents}")
    file(CONFIGURE OUTPUT "${patched}" CONTENT "${contents}" @ONLY)
    set_source_files_properties("${original}" TARGET_DIRECTORY FLAC PROPERTIES HEADER_FILE_ONLY ON)
    target_sources(FLAC PRIVATE "${patched}")
    target_compile_definitions(FLAC PRIVATE HAVE_PTHREAD=1)
    target_include_directories(FLAC PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
endfunction()
