#ifndef APPINFO_H
#define APPINFO_H

// ============================================================
//  个人信息（实验要求：界面上需显示开发者学号、姓名）
//  ↓↓↓ 把下面两行的内容改成自己的学号、姓名即可 ↓↓↓
// ============================================================
#define STUDENT_ID      "2021463050509"
#define STUDENT_NAME    "黄俊豪"
// ============================================================

// ============================================================
//  数据库连接配置（MySQL 8.0，库名 clinic，建库脚本见 db/clinic.sql）
//  也可以通过环境变量临时覆盖，便于换机器演示：
//      CLINIC_DB_HOST / CLINIC_DB_PORT / CLINIC_DB_NAME
//      CLINIC_DB_USER / CLINIC_DB_PWD
// ============================================================
#define DB_HOST     "127.0.0.1"
#define DB_PORT     3306
#define DB_NAME     "clinic"
#define DB_USER     "root"
#define DB_PWD      ""

#endif // APPINFO_H
