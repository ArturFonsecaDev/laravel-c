<?php
return [
    'default' => 'pgsql',
    'connections' => [
        'pgsql' => [
            'driver' => 'pgsql',
            'host' => env('PGHOST', 'postgres'),
            'port' => env('PGPORT', '5432'),
            'database' => env('PGDATABASE', 'benchmark'),
            'username' => env('PGUSER', 'benchmark'),
            'password' => env('PGPASSWORD', 'benchmark'),
            'charset' => 'utf8',
            'prefix' => '',
            'schema' => 'public',
            'sslmode' => 'disable',
            'options' => [
                PDO::ATTR_PERSISTENT => true,
                PDO::ATTR_EMULATE_PREPARES => false,
            ],
        ],
    ],
];
