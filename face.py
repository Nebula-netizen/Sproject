# -*- coding: utf-8 -*-
# 引入依赖包
# 运行前请先安装: pip3 install alibabacloud_facebody20191230

import os
import io
from urllib.request import urlopen
from alibabacloud_facebody20191230.client import Client
from alibabacloud_facebody20191230.models import SearchFaceAdvanceRequest
from alibabacloud_tea_openapi.models import Config
from alibabacloud_tea_util.models import RuntimeOptions


# 1. 全局配置: 初始化客户端配置
config = Config(
    # 请确保系统环境变量中已配置 ALIBABA_CLOUD_ACCESS_KEY_ID 和 SECRET
    access_key_id=os.environ.get('ALIBABA_CLOUD_ACCESS_KEY_ID'),
    access_key_secret=os.environ.get('ALIBABA_CLOUD_ACCESS_KEY_SECRET'),
    
    # 访问域名 (Endpoint) 和 区域 (Region)
    endpoint='facebody.cn-shanghai.aliyuncs.com',
    region_id='cn-shanghai'
)


def recognize():
    """
    阿里云人脸搜索函数
    Returns: 最高匹配分值 (float, 范围 0-100)
    """
    # 2. 构建请求对象
    search_face_request = SearchFaceAdvanceRequest()
    
    # --- 修改 1: 修正文件路径 ---
    # 必须与 main.c 中 wget 下载的路径完全一致
    file_path = './face.jpg' 
    
    # 安全检查：防止文件不存在报错
    if not os.path.exists(file_path):
        print(f"错误: 找不到图片文件 {file_path}")
        return 0.0
        
    try:
        # 打开图片流
        with open(file_path, 'rb') as stream0:
            search_face_request.image_url_object = stream0
            
            # --- 必填参数设置 ---
            search_face_request.db_name = 'default' # 人脸库名称
            search_face_request.limit = 5 # 返回结果数量
            
            # 3. 运行时选项
            runtime_option = RuntimeOptions()
            
            # 4. 初始化客户端并发送请求
            client = Client(config)
            response = client.search_face_advance(search_face_request, runtime_option)
            
            # 5. 解析结果
            result_map = response.body.to_map() 
            match_list = result_map['Data']['MatchList']
            
            # 提取所有匹配项的 Score
            scores = [item['Score'] for item in match_list[0]['FaceItems']]
            highest_score = max(scores)
            
            # --- 修改 2: 分数转换 (0~1 转换为 0~100) ---
            value = round(highest_score * 100, 2) 
            
            print(f"匹配成功! 最高分值: {value}")
            return value
            
    except Exception as error:
        print("API 调用出错:", error)
        print("错误代码:", getattr(error, 'code', 'Unknown'))
        return 0.0


# --- 程序入口 ---
if __name__ == "__main__":
    # 调用函数
    score = recognize()
    print(f"最终返回分值: {score}")