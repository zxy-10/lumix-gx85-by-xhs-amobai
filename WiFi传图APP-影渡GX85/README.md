# 影渡 GX85 · Wi-Fi 传图 Android App

松下 Lumix GX85 / GX80 专用的手机端 Wi-Fi 照片导入工具。相机开 Wi-Fi 热点，手机连上后直接把 JPG / RAW 传到手机，不经过电脑。

## 文件信息

| 项目 | 值 |
| --- | --- |
| 文件名 | `影渡GX85-v1.7.0-gx85.apk`（原始文件名 `base(2).apk`） |
| 大小 | 12,866,220 B |
| SHA-256 | `2f101f20f8635af5f0fa1c78a65708ba3d64383c0025ff8c95d749fd0959eb8b` |
| 应用名称 | 影渡 GX85（CamFerry / LumaLink 体系） |
| 包名 | `com.kitsch.gx85sync.gx85` |
| 版本 | `1.7.0-gx85` |
| 适用机型 | 仅 Panasonic LUMIX DMC-GX85 / GX80 |
| 架构 | arm64-v8a、armeabi-v7a、x86、x86_64 |

内嵌相机连接插件 `assets/plugins/gx85_only.apk`：包名 `dev.camferry.plugin.gx85_only`，版本 `1.12`，相机型号标记 `DMC-GX85`，默认地址 `192.168.54.1`，厂商标识 `Panasonic LUMIX`。

## 怎么用

1. 手机安装本 APK。安装时如系统拦截「安装未知应用 / 安装应用」，按提示允许。
2. 相机进入 Wi-Fi（或按机身 Wi-Fi 键），开启照片共享；手机 Wi-Fi 连接相机热点 `GX85-xxxx`。
3. 打开「影渡 GX85」，按提示安装内置 GX85 插件（首次需要），在相机屏幕点「允许」。
4. 点「从相机导入照片」，选择要导入的 JPG / RAW，开始传输。

## 主要功能

- 只针对 GX85 一台相机的连接与导入，内嵌专用相机插件；不依赖相机厂商官方 App。
- 支持 JPG 与 RAW（可分别切换/筛选），按张或全选导入，支持任务详情与失败重试。
- JPG 固定保存到系统相册 `Pictures/GX85Sync`；RAW 可自定义保存目录，未指定时默认 `Pictures/GX85Sync`（系统相册不支持时回退 `Download/GX85Sync`）。
- 导入记录、去重（仅本次连接内去重）、离线相册查看（宫格 / 列表、白底 / 黑底、放大、分享）。
- 支持分页加载、手动刷新、清理照片缓存、导出脱敏诊断日志。

## 权限与安全

AndroidManifest 声明：`INTERNET`、`ACCESS_NETWORK_STATE`、`FOREGROUND_SERVICE` / `FOREGROUND_SERVICE_DATA_SYNC`、`POST_NOTIFICATIONS`、`READ_EXTERNAL_STORAGE`、`WRITE_EXTERNAL_STORAGE`、`REQUEST_INSTALL_PACKAGES`、`REQUEST_DELETE_PACKAGES`、`DUMP`。其中安装/删除应用权限用于首次安装或升级内置 GX85 插件。

APK 为**编译后的二进制包**，本仓库**不含该 App 的源码**。安装前请核对上面的 SHA-256，只从可信来源获取；第三方 APK 风险自担。传输期间请勿断开相机 Wi-Fi 或退出应用。

## 许可与署名

内嵌插件含 LumaLink 的 Apache License 2.0 许可与 NOTICE，已原样提取到 `第三方许可/` 目录。`Panasonic` 与 `LUMIX` 是 Panasonic Holdings Corporation 的商标；该 App 是独立第三方互操作工具，与松下无隶属、背书或赞助关系。其余 AndroidX / Kotlin / OkHttp / Coil / Media3 等依赖声明见 APK 内 `META-INF/` 与内嵌插件 `assets/licenses/`。
