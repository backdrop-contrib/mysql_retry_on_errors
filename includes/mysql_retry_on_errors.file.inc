<?php

/**
 * Saves files, and retries if there is a temporary database error.
 */
class MysqlRetryOnErrorsFileStorageController extends FileStorageController {
  use MysqlRetryOnErrorsSaveTrait;
}
