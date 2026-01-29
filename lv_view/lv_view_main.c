/*
 * lv_view_video_simple.c
 * 简易视频播放视图 - 透明控件覆盖在视频上
 */
#include "lv_view_main.h"
#include "lvf_router.h"
#include "lvgl/lvgl.h"
#include "lv_style.h"
#include "lv_style_gen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

// 播放器状态
typedef struct {
    pid_t gst_pid;
    int is_playing;
    int is_paused;
    char video_path[256];
} video_player_t;

// 视图数据
typedef struct {
    video_player_t player;
    lv_obj_t *control_panel;   // 透明控制面板
    lv_obj_t *play_btn;
    lv_obj_t *pause_btn;
    lv_obj_t *stop_btn;
    lv_obj_t *status_label;
    lv_obj_t *time_label;
    lv_obj_t *volume_slider;
    lv_obj_t *progress_bar;
} video_view_data_t;

// 样式定义
static lv_style_t style_transparent;
static lv_style_t style_control_panel;
static lv_style_t style_btn;
static lv_style_t style_label;

// 函数声明
static void created(struct lvf_view_ins *vi);
static void destroyed(struct lvf_view_ins *vi);
static void play_btn_event_cb(lv_event_t *e);
static void pause_btn_event_cb(lv_event_t *e);
static void stop_btn_event_cb(lv_event_t *e);
static void volume_event_cb(lv_event_t *e);
static void back_event_cb(lv_event_t *e);
static void start_video(video_player_t *player);
static void stop_video(video_player_t *player);
static void pause_video(video_player_t *player);
static void resume_video(video_player_t *player);
static void update_ui_status(video_view_data_t *data);

/********************* 视图定义 ****************************/
lvf_view_t main_view = {
    .created        = created,
    .before_mount   = NULL,
    .mounted        = NULL,
    .unmounted      = NULL,
    .before_destroy = NULL,
    .destroyed      = destroyed,
};

/********************* 样式初始化（在应用初始化时调用） ****************************/
void video_simple_view_init_styles(void)
{
    // 完全透明样式
    lv_style_init(&style_transparent);
    lv_style_set_bg_opa(&style_transparent, LV_OPA_TRANSP);
    lv_style_set_border_opa(&style_transparent, LV_OPA_TRANSP);
    lv_style_set_outline_opa(&style_transparent, LV_OPA_TRANSP);
    lv_style_set_text_opa(&style_transparent, LV_OPA_COVER);
    
    // 半透明控制面板样式
    lv_style_init(&style_control_panel);
    lv_style_set_bg_color(&style_control_panel, lv_color_hex(0x000000));
    lv_style_set_bg_opa(&style_control_panel, LV_OPA_50); // 50%透明
    lv_style_set_radius(&style_control_panel, 10);
    lv_style_set_pad_top(&style_control_panel, 20);
    lv_style_set_pad_bottom(&style_control_panel, 20);
    lv_style_set_pad_left(&style_control_panel, 20);
    lv_style_set_pad_right(&style_control_panel, 20);
    
    // 按钮样式
    lv_style_init(&style_btn);
    lv_style_set_bg_color(&style_btn, lv_color_hex(0x2F2F2F));
    lv_style_set_bg_color(&style_btn, lv_color_hex(0x4F4F4F));
    lv_style_set_bg_opa(&style_btn, LV_OPA_80);
    lv_style_set_radius(&style_btn, 8);
    lv_style_set_border_width(&style_btn, 0);
    
    // 标签样式
    lv_style_init(&style_label);
    lv_font_t * font_small;
    font_small = &lv_font_montserrat_16;
    lv_style_set_text_font(&style_label, font_small);
    lv_style_set_text_color(&style_label, lv_color_hex(0xffffff));
}

/********************* 视图创建 ****************************/
static void created(struct lvf_view_ins *vi)
{
    // 在创建任何控件前，必须确保样式已初始化
    static int styles_initialized = 0;
    if (!styles_initialized) {
        video_simple_view_init_styles();
        styles_initialized = 1;
    }

    // 分配视图数据
    video_view_data_t *data = malloc(sizeof(video_view_data_t));
    memset(data, 0, sizeof(video_view_data_t));
    vi->user = data;
    
    // 初始化播放器
    strcpy(data->player.video_path, "/oem/SampleVideo_1280x720_5mb.mp4");
    data->player.is_playing = 0;
    data->player.is_paused = 0;
    data->player.gst_pid = 0;
    
    lv_obj_t *cont = vi->o;
    
    // 重要：将整个视图容器设为透明
    lv_obj_add_style(cont,  &style_transparent, 0);
    
    // 获取屏幕尺寸
    lv_coord_t screen_w = lv_obj_get_width(cont);
    lv_coord_t screen_h = lv_obj_get_height(cont);
    
    // 创建顶部控制面板
    data->control_panel = lv_obj_create(cont);
    lv_obj_set_size(data->control_panel, screen_w - 40, 100);
    lv_obj_align(data->control_panel, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_add_style(data->control_panel, &style_control_panel, 0);
    
    // 状态标签
    data->status_label = lv_label_create(data->control_panel);
    lv_label_set_text(data->status_label, "Ready play");
    lv_obj_align(data->status_label, LV_ALIGN_TOP_LEFT, 10, 10);
    lv_obj_add_style(data->status_label, &style_label, 0);
    
    // 时间标签
    data->time_label = lv_label_create(data->control_panel);
    lv_label_set_text(data->time_label, "00:00 / 00:00");
    lv_obj_align(data->time_label, LV_ALIGN_TOP_RIGHT, -10, 10);
    lv_obj_add_style(data->time_label, &style_label, 0);
    
    // 播放按钮
    data->play_btn = lv_btn_create(data->control_panel);
    lv_obj_set_size(data->play_btn, 80, 40);
    lv_obj_align(data->play_btn, LV_ALIGN_BOTTOM_LEFT, 20, -10);
    lv_obj_add_style(data->play_btn, &style_btn, 0);
    lv_obj_t *play_label = lv_label_create(data->play_btn);
    lv_label_set_text(play_label, LV_SYMBOL_PLAY);
    lv_obj_align(play_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_style(play_label, &style_label, 0);
    lv_obj_add_event_cb(data->play_btn, play_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_user_data(data->play_btn, vi);
    
    // 暂停按钮
    data->pause_btn = lv_btn_create(data->control_panel);
    lv_obj_set_size(data->pause_btn, 80, 40);
    lv_obj_align(data->pause_btn,LV_ALIGN_RIGHT_MID, 15, 0);
    lv_obj_add_style(data->pause_btn, &style_btn, 0);
    lv_obj_t *pause_label = lv_label_create(data->pause_btn);
    lv_label_set_text(pause_label, LV_SYMBOL_PAUSE);
    lv_obj_align(pause_label,  LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_style(pause_label, &style_label, 0);
    lv_obj_add_event_cb(data->pause_btn, pause_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_user_data(data->pause_btn, vi);
    
    // 停止按钮
    data->stop_btn = lv_btn_create(data->control_panel);
    lv_obj_set_size(data->stop_btn, 80, 40);
    lv_obj_align(data->stop_btn, LV_ALIGN_RIGHT_MID, 15, 0);
    lv_obj_add_style(data->stop_btn, &style_btn, 0);
    lv_obj_t *stop_label = lv_label_create(data->stop_btn);
    lv_label_set_text(stop_label, LV_SYMBOL_STOP);
    lv_obj_align(stop_label,  LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_style(stop_label, &style_label, 0);
    lv_obj_add_event_cb(data->stop_btn, stop_btn_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_user_data(data->stop_btn, vi);
    
    // 音量滑块
    lv_obj_t *vol_label = lv_label_create(data->control_panel);
    lv_label_set_text(vol_label, LV_SYMBOL_VOLUME_MID);
    lv_obj_align(vol_label, LV_ALIGN_RIGHT_MID, 30, 0);
    lv_obj_add_style(vol_label, &style_label, 0);
    
    data->volume_slider = lv_slider_create(data->control_panel);
    lv_obj_set_size(data->volume_slider, 120, 20);
    lv_obj_align(data->volume_slider, LV_ALIGN_RIGHT_MID, 10, 0);
    lv_slider_set_range(data->volume_slider, 0, 100);
    lv_slider_set_value(data->volume_slider, 80, LV_ANIM_OFF);
    lv_obj_add_event_cb(data->volume_slider, volume_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_user_data(data->volume_slider, vi);
    
    // 创建底部返回按钮（独立于控制面板）
    lv_obj_t *back_btn = lv_btn_create(cont);
    lv_obj_set_size(back_btn, 100, 40);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_add_style(back_btn, &style_btn, 0);
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "Back");
    lv_obj_align(back_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_style(back_label, &style_label, 0);
    lv_obj_add_event_cb(back_btn, back_event_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_set_user_data(back_btn, vi);
    
    // 自动开始播放
    lv_async_call((lv_async_cb_t)play_btn_event_cb, vi);
}

/********************* 视图销毁 ****************************/
static void destroyed(struct lvf_view_ins *vi)
{
    video_view_data_t *data = vi->user;
    
    // 确保停止视频
    if (data && data->player.is_playing) {
        stop_video(&data->player);
    }
    
    if(data) {
        free(data);
        vi->user = NULL;
    }
}

/********************* 事件回调函数 ****************************/
static void play_btn_event_cb(lv_event_t *e)
{
    lvf_view_ins_t *vi;
    if (e) {
        vi = lv_obj_get_user_data(lv_event_get_target(e));
    } else {
        vi = e; // 直接传入vi指针的情况
    }
    
    video_view_data_t *data = vi->user;
    
    if (!data->player.is_playing) {
        start_video(&data->player);
        data->player.is_playing = 1;
        update_ui_status(data);
    }
}

static void pause_btn_event_cb(lv_event_t *e)
{
    lvf_view_ins_t *vi = lv_obj_get_user_data(lv_event_get_target(e));
    video_view_data_t *data = vi->user;
    
    if (data->player.is_playing) {
        if (data->player.is_paused) {
            resume_video(&data->player);
            data->player.is_paused = 0;
            lv_label_set_text(lv_obj_get_child(data->pause_btn, NULL), LV_SYMBOL_PAUSE);
        } else {
            pause_video(&data->player);
            data->player.is_paused = 1;
            lv_label_set_text(lv_obj_get_child(data->pause_btn, NULL), LV_SYMBOL_PLAY);
        }
        update_ui_status(data);
    }
}

static void stop_btn_event_cb(lv_event_t *e)
{
    lvf_view_ins_t *vi = lv_obj_get_user_data(lv_event_get_target(e));
    video_view_data_t *data = vi->user;
    
    if (data->player.is_playing) {
        stop_video(&data->player);
        data->player.is_playing = 0;
        data->player.is_paused = 0;
        update_ui_status(data);
    }
}

static void volume_event_cb(lv_event_t *e)
{
    lvf_view_ins_t *vi = lv_obj_get_user_data(lv_event_get_target(e));
    video_view_data_t *data = vi->user;
    
    if (data->player.is_playing) {
        int vol = lv_slider_get_value(data->volume_slider);
        // 可以通过管道或其他方式发送音量控制命令给GStreamer进程
        char cmd[64];
        snprintf(cmd, sizeof(cmd), "volume volume=%f", vol / 100.0);
        printf("设置音量: %d%%\n", vol);
    }
}

static void back_event_cb(lv_event_t *e)
{
    lvf_view_ins_t *vi = lv_obj_get_user_data(lv_event_get_target(e));
    video_view_data_t *data = vi->user;
    
    // 停止视频
    if (data->player.is_playing) {
        stop_video(&data->player);
    }
    
    // 返回上一个视图
    lvf_router_back(NULL);
}

/********************* 视频控制函数 ****************************/
static void start_video(video_player_t *player)
{
pid_t pid = fork();
    
    if (pid == 0) {
        // 子进程
        printf("[Video] Starting playback with gst-play-1.0...\n");
        
        // 直接使用 gst-play-1.0，系统会自动选择最合适的sink
        execlp("gst-play-1.0", "gst-play-1.0",
               "/oem/SampleVideo_1280x720_5mb.mp4",
               NULL);
        
        // 如果执行失败
        perror("[Video] execlp failed");
        exit(1);
    }
    else if (pid > 0) {
        player->gst_pid = pid;
        printf("[Video] Player started. PID: %d\n", pid);
    }
    else {
        perror("[Video] fork failed");
    }
}

static void stop_video(video_player_t *player)
{
    if (player->gst_pid > 0) {
        printf("[Video] Stopping player (PID: %d)\n", player->gst_pid);
        // 先尝试友好地终止
        kill(player->gst_pid, SIGTERM);
        
        // 等待一小段时间
        sleep(1);
        
        // 检查进程是否已退出，若未退出则强制结束
        if (waitpid(player->gst_pid, NULL, WNOHANG) == 0) {
            kill(player->gst_pid, SIGKILL);
            waitpid(player->gst_pid, NULL, 0); // 等待清理僵尸进程
        }
        
        player->gst_pid = 0;
        player->is_paused = 0;
    }
}

static void pause_video(video_player_t *player)
{
    if (player->gst_pid > 0) {
        printf("暂停视频播放\n");
        kill(player->gst_pid, SIGSTOP);
    }
}

static void resume_video(video_player_t *player)
{
    if (player->gst_pid > 0) {
        printf("恢复视频播放\n");
        kill(player->gst_pid, SIGCONT);
    }
}

/********************* UI状态更新 ****************************/
static void update_ui_status(video_view_data_t *data)
{
    if (!data || !data->status_label) return;
    
    if (data->player.is_playing) {
        if (data->player.is_paused) {
            // 暂停状态
            lv_label_set_text(data->status_label, "Status: Paused");
            // 播放按钮可用，暂停按钮不可用，停止按钮可用
            lv_obj_clear_state(data->play_btn, LV_STATE_DISABLED);
            lv_obj_add_state(data->pause_btn, LV_STATE_DISABLED);
            lv_obj_clear_state(data->stop_btn, LV_STATE_DISABLED);
        } else {
            // 播放状态
            lv_label_set_text(data->status_label, "Status: Playing");
            // 播放按钮不可用，暂停按钮可用，停止按钮可用
            lv_obj_add_state(data->play_btn, LV_STATE_DISABLED);
            lv_obj_clear_state(data->pause_btn, LV_STATE_DISABLED);
            lv_obj_clear_state(data->stop_btn, LV_STATE_DISABLED);
        }
    } else {
        // 停止状态
        lv_label_set_text(data->status_label, "Status: Stopped");
        // 播放按钮可用，暂停按钮不可用，停止按钮不可用
        lv_obj_clear_state(data->play_btn, LV_STATE_DISABLED);
        lv_obj_add_state(data->pause_btn, LV_STATE_DISABLED);
        lv_obj_add_state(data->stop_btn, LV_STATE_DISABLED);
    }
}