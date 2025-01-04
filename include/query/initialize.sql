-- 디바이스 테이블
CREATE TABLE devices (
    id INTEGER PRIMARY KEY,
    type TEXT,                      -- 디바이스 타입
    ieee_addr TEXT UNIQUE NOT NULL,  -- 디바이스의 고유 IEEE 주소
    network_addr INTEGER,            -- 네트워크 주소
    manufacturer_id INTEGER,         -- 제조사 ID
    manufacturer_name TEXT,          -- 제조사 이름
    power_source TEXT,              -- 전원 타입
    model_id TEXT,                  -- 모델 ID
    interview_completed BOOLEAN,     -- 인터뷰 완료 여부
    supported_clusters TEXT,         -- 지원하는 클러스터 목록 (JSON)
    last_seen DATETIME,             -- 마지막 확인 시간
    description TEXT                -- 설명
);

-- 엔드포인트 테이블
CREATE TABLE endpoints (
    id INTEGER PRIMARY KEY,
    device_id INTEGER NOT NULL,      -- devices 테이블 참조
    endpoint_id INTEGER NOT NULL,    -- 엔드포인트 번호
    profile_id INTEGER,             -- 프로파일 ID
    device_type_id INTEGER,         -- 디바이스 타입 ID
    FOREIGN KEY (device_id) REFERENCES devices(id),
    UNIQUE (device_id, endpoint_id)
);

-- 클러스터 테이블
CREATE TABLE clusters (
    id INTEGER PRIMARY KEY,
    endpoint_id INTEGER NOT NULL,    -- endpoints 테이블 참조
    cluster_id INTEGER NOT NULL,     -- 클러스터 ID
    direction TEXT NOT NULL,         -- 'in' 또는 'out'
    name TEXT,                      -- 클러스터 이름
    FOREIGN KEY (endpoint_id) REFERENCES endpoints(id),
    UNIQUE (endpoint_id, cluster_id, direction)
);

-- 속성 테이블
CREATE TABLE attributes (
    id INTEGER PRIMARY KEY,
    cluster_id INTEGER NOT NULL,     -- clusters 테이블 참조
    attribute_id INTEGER NOT NULL,   -- 속성 ID
    name TEXT,                      -- 속성 이름
    type TEXT NOT NULL,             -- 데이터 타입
    access TEXT,                    -- 접근 권한
    value TEXT,                     -- 현재 값 (JSON으로 저장)
    last_update DATETIME,           -- 마지막 업데이트 시간
    FOREIGN KEY (cluster_id) REFERENCES clusters(id),
    UNIQUE (cluster_id, attribute_id)
);

-- 그룹 테이블
CREATE TABLE groups (
    id INTEGER PRIMARY KEY,
    group_id INTEGER UNIQUE NOT NULL, -- 그룹 ID
    name TEXT                        -- 그룹 이름
);

-- 그룹 멤버십 테이블
CREATE TABLE group_members (
    group_id INTEGER NOT NULL,
    endpoint_id INTEGER NOT NULL,
    FOREIGN KEY (group_id) REFERENCES groups(id),
    FOREIGN KEY (endpoint_id) REFERENCES endpoints(id),
    PRIMARY KEY (group_id, endpoint_id)
);