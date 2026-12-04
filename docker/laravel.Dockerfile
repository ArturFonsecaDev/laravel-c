FROM composer:2.8.12 AS composer
FROM php:8.4.16-fpm-bookworm
RUN apt-get update && apt-get install -y --no-install-recommends \
    libpq-dev libonig-dev libzip-dev unzip curl \
    && docker-php-ext-install -j2 pdo_pgsql mbstring zip opcache \
    && rm -rf /var/lib/apt/lists/*
COPY --from=composer /usr/bin/composer /usr/local/bin/composer
WORKDIR /app
COPY baseline/laravel/composer.* ./
RUN composer install --no-dev --no-interaction --prefer-dist --no-scripts --no-autoloader
COPY baseline/laravel/ ./
RUN mkdir -p bootstrap/cache storage/framework/cache storage/framework/sessions \
    storage/framework/views storage/logs \
    && composer dump-autoload --no-dev --classmap-authoritative --no-scripts \
    && chown -R www-data:www-data bootstrap/cache storage
COPY docker/php.ini /usr/local/etc/php/conf.d/benchmark.ini
COPY docker/fpm.conf /usr/local/etc/php-fpm.d/zz-benchmark.conf
COPY docker/laravel-entrypoint.sh /usr/local/bin/laravel-entrypoint
ENTRYPOINT ["sh", "/usr/local/bin/laravel-entrypoint"]
CMD ["php-fpm", "-F"]
